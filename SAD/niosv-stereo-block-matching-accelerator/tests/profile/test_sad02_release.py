"""Profile propagation and fail-closed release gates, without a board or compiler."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'scripts'))
import prepare_sad02 as prep
from sad_profile import load_profile,render

class SAD2Profile(unittest.TestCase):
    def test_isolated_prepare_entrypoint(self):
        subprocess.run([sys.executable, '-I', str(ROOT/'scripts/prepare_sad02.py'), '--help'], check=True, capture_output=True)

    def test_custom_profile(self):
        with tempfile.TemporaryDirectory() as d:
            f=Path(d)/'registry.json';p=dict(width=84,height=23,cores=1,window=3,lanes=9,max_pairs=7)
            def select(**kw):f.write_text(json.dumps({'sad2-custom':dict(p,**kw)}));return load_profile('sad2-custom',f)
            self.assertEqual(select(),p);self.assertIn('IMG_W 84 IMG_H 23',render(p,'tcl'));self.assertIn('#define SAD_LANES 9',render(p,'c').splitlines())
            for bad in (dict(cores=2),dict(width=85),dict(width=1920,height=1080,max_pairs=100)):
                with self.subTest(bad=bad),self.assertRaises(ValueError):select(**bad)

    def test_timing_gate(self):
        text="Type : Slow Model Setup 'core'\nSlack : 0.257\nTNS : 0.000\nType : Fast Model Hold 'sdr_pin'\nSlack : 0.017\nTNS : 0.000\n"
        self.assertEqual(prep.slacks(text),dict(Setup=0.257,Hold=0.017))
        for bad in (text.replace('0.017','-0.001'),text.replace('sdr_pin','nothing'),text.split('TNS')[0], ''):
            with self.assertRaises(ValueError):prep.slacks(bad)

if __name__=='__main__':unittest.main()
