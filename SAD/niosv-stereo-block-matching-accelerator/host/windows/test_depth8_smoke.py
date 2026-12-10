"""Exercise the physical fixture and real host artifact writer without USB."""
import json
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch

import depth8
import depth8_smoke as smoke


class SmokeTests(unittest.TestCase):
    def test_fixture_and_capture(self):
        with tempfile.TemporaryDirectory() as tmp:
            inputs, repeat, out = (Path(tmp)/name for name in ('inputs', 'repeat', 'run'))
            for folder in (inputs, repeat):
                smoke.generate(folder)
            for path in inputs.iterdir():
                self.assertEqual(path.read_bytes(), (repeat/path.name).read_bytes())
            manifest = inputs/'pairs.json'
            for pair, d in zip(json.loads(manifest.read_bytes())['pairs'], (1, 63), strict=True):
                l, r = ((inputs/pair[k]).read_bytes() for k in ('left', 'right'))
                self.assertEqual((len(l), len(r)), (640*480, 640*480))
                for y in range(480):
                    a = y*640
                    self.assertEqual(len(set(l[a:a+256])), 256)
                    self.assertEqual(l[a+d:a+640], r[a:a+640-d])

            def reply(stream, sid, kind, index, size):
                if kind == 0x83:
                    return struct.pack('<7I', 0x53414432, 640, 480, 11, 64, 1, 100)
                if kind == 0x84:
                    row = bytes([255])*73 + bytes([(126, 2)[index]])*567
                    return struct.pack('<4I', 80, 120, 50000000, index) + b'\xff'*6400 + row*470
                return b''

            with patch.object(depth8.Stream, 'send'), patch.object(depth8, 'expect', reply):
                depth8.capture(None, manifest, out)
            smoke.check(out)
            pgm = out/'001.depth.u8.pgm'
            original = pgm.read_bytes()
            pixels = len(original)-640*480
            for pos, value, reason in [(1, 50, 'header'), (pixels+639, 2, 'margin'),
                                       (pixels+6400+72, 2, 'margin'),
                                       (pixels+6400+73, 255, 'crop'), (-1, 63, 'crop')]:
                with self.subTest(pos=pos):
                    bad = bytearray(original)
                    bad[pos] = value
                    pgm.write_bytes(bad)
                    with self.assertRaisesRegex(ValueError, reason):
                        smoke.check(out)
            pgm.write_bytes(original[:-1])
            with self.assertRaisesRegex(ValueError, 'length'):
                smoke.check(out)
            pgm.write_bytes(original)
            meta_path = out/'metadata.json'
            meta = json.loads(meta_path.read_bytes())
            meta['lut'][63] = 63
            meta_path.write_text(json.dumps(meta))
            with self.assertRaisesRegex(ValueError, 'lut'):
                smoke.check(out)
