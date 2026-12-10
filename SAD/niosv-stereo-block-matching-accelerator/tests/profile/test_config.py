"""Cross-stack geometry contract. Run: python -B tests/profile/test_config.py -v"""
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib

ROOT = Path(__file__).resolve().parents[2]
CLI = ROOT / 'scripts/sad_profile.py'
FW = ROOT / 'software/batch'
PROFILE = dict(width=160, height=60, window=5, lanes=12, cores=2, max_pairs=3)


def packet(kind, index, payload=b''):
    body = struct.pack('<6I', 0x31424153, 1, kind, 7, index, len(payload)) + payload
    return body + struct.pack('<I', zlib.crc32(body))


class ProfileTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory(prefix='sad geometry ')
        self.addCleanup(temp.cleanup)
        self.work = Path(temp.name)
        self.config = self.work / 'profiles.json'
        self.configure()

    def configure(self, **changes):
        self.config.write_text(json.dumps({'isp1362': {**PROFILE, **changes}}), encoding='utf-8')

    def cli(self, fmt):
        return subprocess.run([sys.executable, '-B', CLI, 'isp1362', '--format', fmt],
                              cwd=self.work, env={**os.environ, 'SAD_PROFILES': str(self.config)},
                              capture_output=True, text=True, timeout=20)

    def emit(self, fmt):
        result = self.cli(fmt)
        self.assertEqual(result.returncode, 0, result.stderr)
        return result.stdout

    def test_invalid_profiles(self):
        self.assertEqual(json.loads(self.emit('json')), PROFILE)
        for change in ({'height': 0}, {'width': True}, {'cores': 0}, {'lanes': 0},
                       {'window': 161}, {'max_pairs': -1}):
            with self.subTest(change=change):
                self.configure(**change)
                result = self.cli('c')
                self.assertNotEqual(result.returncode, 0)
                self.assertFalse(result.stdout.strip(), 'invalid header must not be emitted')

    def test_native_tcl(self):
        # Replay the build prelude and real system.tcl; intercept only Qsys calls.
        stub = '''package provide qsys 22.1
foreach name {create_system set_project_property add_instance add_connection
              set_connection_parameter_value add_interface set_interface_property save_system} {
    proc $name args {}
}
proc set_instance_parameter_value {instance key value} {
    if {$instance eq "sad"} {set ::sad($key) $value}
}
set cypress 0
'''
        script = stub + self.emit('tcl') + '\n' + (ROOT/'hardware/de2_native/system.tcl').read_text()
        script += '\nlist $sad(IMG_W) $sad(IMG_H) $sad(K) $sad(LANES) $sad(N)'
        try:
            import tkinter
        except ImportError:
            tcl = self.work/'test.tcl'
            prelude, last = script.rsplit('\n', 1)
            tcl.write_text(f'{prelude}\nputs [{last}]\n', encoding='utf-8')
            result = subprocess.run(['tclsh', tcl], capture_output=True, text=True, timeout=20)
            self.assertEqual(result.returncode, 0, result.stderr)
            actual = result.stdout.strip()
        else:
            actual = tkinter.Tcl().eval(script)
        self.assertEqual(actual, '160 60 5 12 2')

    def compile_service(self):
        cc = os.environ.get('CC') or shutil.which('cc') or shutil.which('gcc') or shutil.which('clang')
        header = self.work/'sad_profile.h'
        header.write_text(self.emit('c'), encoding='utf-8')
        if not cc:
            self.skipTest('native C compiler (cc/gcc/clang) not found')
        # Only the transport, timer and accelerator are stubs. Firmware owns
        # framing, batch layout, border handling and packing of disparity bits.
        driver = self.work/'driver.c'
        driver.write_text(r'''#include "batch.h"
#include <stdio.h>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif
static uint32_t ram[B_BYTES/4];
_Static_assert(B_WIDTH==160 && B_HEIGHT==60 && B_MAX==3, "wrong profile");
_Static_assert(B_PAIR==19200 && B_SCRATCH==57600 && B_BYTES==134400, "wrong layout");
static int rd(void *p,unsigned n){return fread(p,1,n,stdin)==n ? (int)n : -1;}
static int wr(const void *p,unsigned n){return fwrite(p,1,n,stdout)==n ? (int)n : -1;}
static uint32_t tick(void){static uint32_t t; return ++t;}
static uint32_t status(void){return 2;}
static int start(unsigned in,unsigned out){
    if(in!=0 || out!=57600) return B_CONFIG;
    for(unsigned i=0;i<9600;i++) ram[out/4+i]=0x80000000u | (7u<<13) | 123u /* K=5: 13 cost bits */;
    return B_OK;
}
int main(void){
#ifdef _WIN32
    _setmode(_fileno(stdin),_O_BINARY); _setmode(_fileno(stdout),_O_BINARY);
#endif
    struct batch s;
    struct batch_io io={rd,wr,(uint8_t*)ram,50000000,tick,start,status};
    batch_init(&s,&io,100);
    int rc;
    while((rc=batch_step(&s))==B_OK) {}
    return rc==B_IO || rc==B_HEADER ? 0 : 1;
}
''', encoding='ascii')
        exe = self.work/('service.exe' if os.name == 'nt' else 'service')
        result = subprocess.run([cc, '-std=c11', '-include', header, '-I', self.work, '-I', FW,
                                 driver, FW/'batch.c', '-o', exe], capture_output=True, text=True, timeout=30)
        self.assertEqual(result.returncode, 0, result.stderr)
        return exe

    def exchange(self, data):
        return subprocess.run([self.compile_service()], input=data, capture_output=True,
                              check=True, timeout=10).stdout

    def test_non_packet_aligned_pair(self):
        # 37 full 512-byte chunks + 256 bytes. No wire padding before CRC or RUN.
        pair = bytes(range(256))*75
        replies = self.exchange(packet(1, 1) + packet(2, 0, pair) + packet(3, 1) + packet(4, 0))
        disparity = b'\xff'*640 + (b'\xff'*15 + b'\x07'*145)*56
        telemetry = struct.pack('<4I', 1, 2, 50000000, 0)
        expected = packet(0x81, 1) + packet(0x81, 0) + packet(0x82, 0, telemetry+disparity) + packet(0x81, 0)
        self.assertEqual(len(replies), len(expected), 'truncated or oversized firmware response')
        self.assertEqual(replies, expected)

    def test_host_transfer_and_shape(self):
        from io import BytesIO
        import runpy
        from unittest.mock import patch

        pair = bytes(19200)
        disparity = b'\xff'*640 + (b'\xff'*15 + b'\x07'*145)*56
        incoming = BytesIO(packet(0x81, 1) + packet(0x81, 0) +
                           packet(0x82, 0, struct.pack('<4I', 8, 17, 50000000, 0)+disparity) +
                           packet(0x81, 0))
        outgoing = BytesIO()

        class Bulk:
            packet = 512

            def read(self, n, timeout):
                return incoming.read(n)

            def write(self, data, timeout):
                return outgoing.write(data)

        with patch.dict(os.environ, SAD_PROFILES=str(self.config)), patch.object(sys, 'path', sys.path[:]):
            host = runpy.run_path(str(ROOT/'host/windows/batch.py'))
            saved = []
            host['run'](Bulk(), [pair], 7, 3000, lambda i, data, row: saved.append((i, data)))
            self.assertEqual(saved, [(0, disparity)])
            self.assertEqual(outgoing.getvalue(), packet(1, 1)+packet(2, 0, pair)+packet(3, 1)+packet(4, 0))
            for pairs in ([pair]*4, [pair[:-1]]):
                with self.subTest(count=len(pairs)), self.assertRaises(ValueError):
                    host['run'](None, pairs, 7, 3000, None)  # reject before USB access

            # Same byte count, different row stride: lengths alone cannot catch this.
            plane = self.work/'image.raw'
            plane.write_bytes(bytes(9600))
            manifest = dict(width=160, height=60, rectified=True, pairs=[dict(left=plane.name, right=plane.name)],
                            calibration=dict(focal_px=10, baseline_m=1, cx_left_minus_right_px=0))
            path = self.work/'manifest.json'
            path.write_text(json.dumps(manifest), encoding='utf-8')
            self.assertEqual(host['load'](path)[2], [pair])
            path.write_text(json.dumps(dict(manifest, width=120, height=80)), encoding='utf-8')
            with self.assertRaises(ValueError):
                host['load'](path)

    def test_firmware_rejects_wrong_pair_length(self):
        wrong = packet(2, 0, bytes(19204))[:24]  # rejection before reading any payload
        self.assertEqual(self.exchange(packet(1, 1)+wrong),
                         packet(0x81, 1) + packet(0xff, 0, struct.pack('<I', 1)))


if __name__ == '__main__':
    unittest.main()
