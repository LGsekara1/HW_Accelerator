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
    def test_preflight_rejects_stale_external_bundle(self):
        with tempfile.TemporaryDirectory() as d:
            folder=Path(d); registry={'sad2-vga':load_profile('sad2-vga')}
            def snapshot():
                (folder/'sad_profiles.json').write_text(json.dumps(registry))
                hashes={k:prep.sha(folder/k) for k in ('image.sof','sad_profiles.json')}
                (folder/'sha256.json').write_text(json.dumps(hashes))
            (folder/'image.sof').write_bytes(b'preflight test only')
            cmd=[sys.executable,'-I',str(ROOT/'host/windows/sad02_board.py'),'check','sad2-vga',str(folder),'--profile','sad2-vga']
            snapshot(); subprocess.run(cmd, check=True, capture_output=True)
            registry['sad2-vga']['max_pairs']=1 if registry['sad2-vga']['max_pairs']!=1 else 2
            snapshot(); result=subprocess.run(cmd,capture_output=True,text=True)
            self.assertNotEqual(result.returncode,0); self.assertIn('differs from selected registry',result.stderr)

    def test_license_warning_overrides_success_and_any_existing_sof(self):
        with tempfile.TemporaryDirectory() as d:
            sof=Path(d)/'image.sof';sof.write_bytes(bytes(2048))
            with self.assertRaisesRegex(ValueError,'Nios V/m IP license'):
                prep.assembled("Warning (115003): Can't generate programming files\nQuartus Prime Assembler was successful",sof)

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
