import json
from pathlib import Path
import struct
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import Mock

import sad02_board as board
import batch


class BoardTests(unittest.TestCase):
    p = dict(width=24, height=8, window=3, lanes=5, cores=1, max_pairs=3)
    descriptor = (0x53414432, 24, 8, 3, 5, 1, 3)

    def io(self, msg):
        io = Mock()
        reply = bytearray(msg)
        def read(n, _):
            chunk = reply[:n]
            del reply[:n]
            return chunk
        io.packet = 1
        io.read.side_effect = read
        io.write.side_effect = lambda data, _: len(data)
        return io

    def test_info(self):
        payload = struct.pack('<7I', *self.descriptor)
        io = self.io(batch.frame(0x83, 19, 0, payload))
        observed = batch.verify_sad2(batch.Stream(io, 1000, profile=self.p), 19, self.p)
        self.assertEqual(observed, dict(self.p, accelerator_id=0x53414432))
        self.assertEqual(io.write.call_args.args[0], batch.frame(5, 19, 0))

    def test_rejected_info_never_begins(self):
        payload = struct.pack('<7I', *self.descriptor)
        msg = batch.frame(0x83, 19, 0, payload)
        wrong = [b'', msg[:-1]+bytes([msg[-1]^1]), batch.frame(0x83,19,1,payload),
                 batch.frame(0x83,18,0,payload), batch.frame(0x83,19,0,payload[:4]),
                 batch.frame(0x81,19,0)]
        for i in range(7):
            words = list(self.descriptor)
            words[i] -= 1
            wrong.append(batch.frame(0x83,19,0,struct.pack('<7I', *words)))
        for response in wrong:
            with self.subTest(response=response):
                io = self.io(response)
                with self.assertRaises(ValueError):
                    batch.run(io, [bytes(24*8*2)], 19, 1000, self.fail, profile=self.p, require_sad2=True)
                self.assertEqual([call.args[0] for call in io.write.call_args_list], [batch.frame(5,19,0)])

    def test_fixture_against_scalar_sad(self):
        pairs, refs = board.fixture(self.p, 3)
        self.assertEqual((pairs, refs), board.fixture(self.p, 3))
        self.assertEqual(len(set(pairs)), 3)
        w,h,k,lanes = 24,8,3,5
        for i, (pair, ref) in enumerate(zip(pairs, refs)):
            left,right = pair[:w*h],pair[w*h:]
            for y in range(h):
                for x in range(w):
                    d = 255
                    if x >= k+lanes-2 and y >= k-1:
                        costs = [sum(abs(left[pos]-right[pos-shift]) for dy in range(k) for dx in range(k)
                                     for pos in [(y-dy)*w+x-dx]) for shift in range(lanes)]
                        self.assertEqual(costs.count(0), lanes if i == 2 else 1)
                        d = costs.index(min(costs))
                    self.assertEqual(ref[y*w+x], d)

    def test_package_fails_closed(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            p = dict(self.p, width=640, height=480)
            def check(name='named'):
                return board.package(root, 'sad2-vga', name)[0]
            with self.assertRaises(FileNotFoundError): check()
            snap = root/'sad_profiles.json'
            snap.write_text(json.dumps({'named':p}))
            sof = root/'image.sof'
            sof.write_bytes(b'unit test only')
            hashes = {path.name:board.digest(path) for path in (snap,sof)}
            index = root/'sha256.json'
            index.write_text(json.dumps(hashes))
            self.assertEqual(check(), p)
            with self.assertRaises(ValueError): check('absent')
            with self.assertRaises(ValueError): board.package(root,'sad2-1080p','named')
            for file in (sof,snap):
                old = file.read_bytes(); file.write_bytes(old+b' ')
                with self.assertRaisesRegex(ValueError, 'SHA256 mismatch'): check()
                file.write_bytes(old)
            index.write_text(json.dumps({sof.name:hashes[sof.name]}))
            with self.assertRaises(ValueError): check()
