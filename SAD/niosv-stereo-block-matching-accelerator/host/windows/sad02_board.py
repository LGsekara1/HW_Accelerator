"""SAD2 connected-board runner. No offline transport or implicit build profile."""
import argparse
import csv
import hashlib
import json
import os
from pathlib import Path
import re
import secrets
import sys
import time

sys.path.insert(0, str(Path(__file__).resolve().parent))
import batch

MODES = {'sad2-vga': (640, 480), 'sad2-1080p': (1920, 1080)}


def digest(path):
    with path.open('rb') as f:
        h = hashlib.sha256()
        for block in iter(lambda: f.read(1024*1024), b''):
            h.update(block)
    return h.hexdigest()


def package(folder, mode, name):
    folder = folder.resolve(strict=True)
    def unique(items):
        if len(dict(items)) != len(items):
            raise ValueError('duplicate SHA manifest entry')
        return dict(items)
    hashes = json.loads((folder/'sha256.json').read_text(encoding='utf-8-sig'), object_pairs_hook=unique)
    if not isinstance(hashes, dict) or not {'image.sof', 'sad_profiles.json'} <= hashes.keys():
        raise ValueError('sha256.json must cover image.sof and sad_profiles.json')
    for filename, expected in hashes.items():
        path = (folder/filename).resolve(strict=True)
        if Path(filename).anchor or '..' in Path(filename).parts or folder not in path.parents:
            raise ValueError('SHA path outside image directory')
        if not re.fullmatch('[0-9a-fA-F]{64}', expected) or digest(path) != expected.lower():
            raise ValueError(f'{path}: SHA256 mismatch')
    if not (folder/'image.sof').stat().st_size:
        raise ValueError('empty FPGA image')
    profile = batch.load_profile(name, folder/'sad_profiles.json')
    if mode != name and mode in MODES and (profile['width'], profile['height']) != MODES[mode]:
        raise ValueError(f'{name}: build resolution does not match {mode}')
    return profile, hashes


def fixture(p, count):
    """R(x)=L(x+d); odd x multiplier is a permutation mod 256. With <=64
    lanes, every wrong offset differs at every pixel. Flat third pair ties at 0.
    Construct entire rows in C via bytes slicing/repetition (no pixel SAD loop).
    """
    w, h, k, lanes = (p[s] for s in ('width', 'height', 'window', 'lanes'))
    y0, x0 = k-1, k+lanes-2
    pairs, refs = [], []
    for i, d in enumerate((min(1, lanes-1), lanes-1, 0)[:count]):
        if i == 2:
            pairs.append(bytes([93])*(2*w*h))
        else:
            tile = bytes((x*(29+2*i)+37*i) % 256 for x in range(256)) * ((w+d+510)//256+1)
            starts = [(y*(17+2*i)) % 256 for y in range(h)]
            pairs.append(b''.join(tile[a+shift:a+shift+w] for shift in (0, d) for a in starts))
        refs.append(b'\xff'*(y0*w) + (b'\xff'*x0+bytes([d])*(w-x0))*(h-y0))
    return pairs, refs


def capture(out, profile, hashes, name, pairs, refs, hold):
    out.mkdir(parents=True, exist_ok=False)
    def save(i, data, row):
        (out/f'{i:03}.disp.u8').write_bytes(data)
        w = profile['width']
        if refs is not None:
            if data != refs[i]:
                raise ValueError(f'frame {i}: disparity differs from known answer; ACK withheld')
        else:
            # batch.run already checked all codes and invalid borders. 255 is
            # not valid inside a complete search window, even without an oracle.
            x0 = profile['window'] + profile['lanes'] - 2
            if any(255 in data[y*w+x0:(y+1)*w] for y in range(profile['window']-1, profile['height'])):
                raise ValueError(f'frame {i}: invalid interior pixel; ACK withheld')
        row.update(map_sha256=hashlib.sha256(data).hexdigest(), ack0_hold_ns=0)
        if hold and i == 0:
            start = time.perf_counter_ns()
            time.sleep(2)
            row['ack0_hold_ns'] = time.perf_counter_ns() - start
        with (out/'telemetry.csv').open('a', newline='') as f:
            writer = csv.DictWriter(f, fieldnames=row)
            if not i:
                writer.writeheader()
            writer.writerow(row)

    try:
        with batch.usb_device(0x09fb, 0x0de2, 0, endpoints=(0x02, 0x81)) as io:
            stats = batch.run(io, pairs, secrets.randbelow(0xffffffff)+1, 120000, save,
                              profile=profile, require_sad2=True, progress=lambda m: print(m, flush=True))
        stats.update(profile_name=name, artifact_sha256=hashes, reference_checked=refs is not None,
                     input_pair_sha256=[hashlib.sha256(pair).hexdigest() for pair in pairs])
        (out/'complete.json').write_text(json.dumps(stats, indent=2), encoding='utf-8')
        print(f'PASS: {out}', flush=True)
    except Exception as exc:
        (out/'failure.txt').write_text(str(exc), encoding='utf-8')
        raise


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=['check', 'run'])
    parser.add_argument('mode', help='SAD2 profile name (including custom registry entries)')
    parser.add_argument('image_dir', type=Path)
    parser.add_argument('--profile', default=os.environ.get('SAD_PROFILE'))
    parser.add_argument('--out', type=Path)
    parser.add_argument('--manifest', type=Path)
    parser.add_argument('--reference', type=Path)
    args = parser.parse_args()
    name = args.profile or args.mode
    p, hashes = package(args.image_dir, args.mode, name)
    if p != batch.load_profile(name):
        raise ValueError(f'{name}: image snapshot differs from selected registry; rebuild rather than programming stale settings')
    if not re.fullmatch(r'sad2-[a-z0-9-]+', args.mode):
        raise ValueError('select a sad2-* profile')
    if args.reference and not args.manifest:
        raise ValueError('reference requires manifest')
    if args.action == 'check':
        return
    if args.out is None:
        parser.error('run requires --out')
    if args.manifest:
        _, _, pairs = batch.load(args.manifest, profile=p)
        refs = None if not args.reference else [(args.reference/f'{i:03}.disp.u8').read_bytes() for i in range(len(pairs))]
        for ref in refs or []:
            batch.validate_map(ref, profile=p)
        capture(args.out/'custom', p, hashes, name, pairs, refs, False)
    else:
        pairs, refs = fixture(p, 3)
        cases = [('one', 1, False), ('three', 3, False)]
        cases = [c for c in cases if c[1] <= p['max_pairs']]
        if args.mode == 'sad2-vga' and p['max_pairs'] >= 3:
            cases.append(('held-ack', 3, True))
        for case, count, hold in cases:
            capture(args.out/case, p, hashes, name, pairs[:count], refs[:count], hold)


if __name__ == '__main__':
    try:
        main()
    except Exception as exc:
        sys.exit(f'STOP: {exc}. No fallback or retry.')
