"""Generate a synthetic SAD2 VGA batch, or independently check its depth8 capture."""
import argparse
from decimal import Decimal
import json
from pathlib import Path
import sys

CAL = dict(focal_px=126, baseline_m=0.1, cx_left_minus_right_px=0)
PAIRS = [dict(left=f'd{d}-left.raw', right=f'd{d}-right.raw') for d in (1, 63)]


def profile():
    registry = Path(__file__).resolve().parents[2]/'config'/'sad_profiles.json'
    p = json.loads(registry.read_bytes())['sad2-vga']
    if (p['width'], p['height'], p['window'], p['lanes']) != (640, 480, 11, 64):
        raise ValueError('fixture requires VGA K=11 and 64 disparities')
    return p


def generate(out):
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from sad02_board import fixture
    p = profile()
    images, _ = fixture(p, 2)
    out.mkdir(parents=True, exist_ok=False)
    n = p['width']*p['height']
    for pair, image in zip(PAIRS, images, strict=True):
        (out/pair['left']).write_bytes(image[:n])
        (out/pair['right']).write_bytes(image[n:])
    manifest = dict(**p, rectified=True, pairs=PAIRS, calibration=CAL,
                    note='Synthetic smoke fixture only; not a measured camera calibration.')
    (out/'pairs.json').write_text(json.dumps(manifest, indent=2), encoding='utf-8')


def check(out):
    # Oracle never uses captured LUT values, the host quantizer or fixture refs.
    meta = json.loads((out/'metadata.json').read_bytes())
    done = json.loads((out/'complete.json').read_bytes())
    expected = dict(profile=profile(), pairs=PAIRS, accelerator_id=0x53414432,
                    invalid=255, saturation=254, calibration={k:str(v) for k,v in CAL.items()},
                    lut=[255]+[(252+d)//(2*d) for d in range(1, 64)])
    for key, value in expected.items():
        if meta.get(key) != value:
            raise ValueError(f'metadata mismatch: {key}')
    if Decimal(meta['metres_per_code']) != Decimal('0.10'):
        raise ValueError('metadata mismatch: metres_per_code')
    if not meta['session'] or done['session'] != meta['session'] or [
            t['frame_id'] for t in done['telemetry']] != [0, 1]:
        raise ValueError('incomplete or mismatched capture session')
    header = b'P5\n640 480\n255\n'
    for i, code in enumerate((126, 2)):
        path = out/f'{i:03}.depth.u8.pgm'
        pgm = path.read_bytes()
        if not pgm.startswith(header) or len(pgm) != len(header)+640*480:
            raise ValueError(f'{path}: wrong P5 header or payload length')
        # First complete SAD window ends at (K+LANES-2,K-1) = (73,10).
        for y in range(480):
            start = len(header)+640*y
            row = pgm[start:start+640]
            border = 640 if y < 10 else 73
            if row[:border] != b'\xff'*border:
                raise ValueError(f'{path}: invalid margin mismatch at row {y}')
            if row[border:] != bytes([code])*(640-border):
                raise ValueError(f'{path}: expected depth code {code} in crop at row {y}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=('generate', 'check'))
    parser.add_argument('directory', type=Path)
    args = parser.parse_args()
    try:
        if args.action == 'generate':
            generate(args.directory)
            print(args.directory/'pairs.json')
        else:
            check(args.directory)
            print('PASS: VGA depth8 capture, d=1 -> 126 and d=63 -> 2; all margins invalid (255)')
    except (OSError, ValueError, KeyError, TypeError, ArithmeticError) as exc:
        parser.exit(1, f'STOP: {exc}\n')
