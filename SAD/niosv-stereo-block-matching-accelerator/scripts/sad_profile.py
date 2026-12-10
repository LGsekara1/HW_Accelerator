"""Read the board geometry once; emit the selected profile for build tools."""
import argparse
import json
import os
from pathlib import Path

CONFIG = Path(__file__).resolve().parents[1] / 'config'
PROFILES = CONFIG / 'sad_profiles.json'
KEYS = ('width', 'height', 'cores', 'window', 'lanes', 'max_pairs')


def load_profile(name, path=None):
    registry = Path(path or os.environ.get('SAD_PROFILES') or PROFILES)
    profiles = json.loads(registry.read_text(encoding='utf-8'))
    if not isinstance(profiles, dict) or name not in profiles:
        raise ValueError(f'{registry}: missing profile {name!r}')
    p = profiles[name]
    if (not isinstance(p, dict) or p.keys() != set(KEYS) or
            not all(type(v) is int and v > 0 for v in p.values())):
        raise ValueError(f'{name}: expected positive integers for exactly {", ".join(KEYS)}')
    w, h, n, k, lanes, count = (p[key] for key in KEYS)
    if w % 4:
        raise ValueError(f'{name}: width must be a multiple of 4 for tightly packed input rows')
    if w > 2048 or h > 2048 or lanes > 64 or n > 64 or k > 63 or k % 2 == 0:
        raise ValueError(f'{name}: supported sizes up to 2048x2048, 1..64 cores/lanes and odd windows 1..63')
    if w < k + lanes - 1 or h < k or n > h - k + 1:
        raise ValueError(f'{name}: image must contain a full search window and at least one valid output row per core')
    if name == 'parent-sram':
        if count != 1 or 7*w*h > 2*1024**2:
            raise ValueError(f'{name}: the SRAM app needs one pair and 7 bytes/pixel within 2 MiB')
    elif name.startswith('sad2-'):
        if n != 1:
            raise ValueError('SAD2 has one strip; lanes selects the disparity count')
        if count > 100 or (count*2 + 2)*w*h > 128*1024**2:
            raise ValueError('inputs and two packed SAD2 output slots must fit 128 MiB SDRAM; max 100 pairs')
    elif count > 100 or (count*2 + 8)*w*h > 128*1024**2:
        raise ValueError(f'{name}: inputs and two SAD1 output slots must fit 128 MiB SDRAM (SAB1 supports at most 100 pairs)')
    return p


def render(profile, fmt):
    p = profile
    if fmt == 'json':
        return json.dumps(p, indent=2) + '\n'
    if fmt == 'tcl':
        return ('set sad_geometry {{N {cores} K {window} IMG_W {width} IMG_H {height} LANES {lanes}}}\n').format(**p)
    if fmt != 'c':
        raise ValueError(f'unsupported format: {fmt}')
    # Mirror stereo_sad_datapath: SAD_W = PIXEL_W + $clog2(K*K).
    bits = dict(cost_bits=8 + (p['window']**2 - 1).bit_length(),
                disp_bits=max(1, (p['lanes'] - 1).bit_length()))
    return ('/* Generated from sad_profiles.json; do not edit. */\n#pragma once\n' +
            ''.join(f'#define SAD_{key.upper()} {v}\n' for key, v in
                    [(key, p[key]) for key in KEYS] + list(bits.items())))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('name', help='registry key, e.g. sad2-vga or sad2-1080p')
    parser.add_argument('--format', choices=['c', 'tcl', 'json'], default='json')
    parser.add_argument('--output', type=Path, help='write to a file instead of stdout')
    parser.add_argument('--check', type=Path, metavar='FILE', help='fail if FILE differs from the rendered profile')
    args = parser.parse_args()
    if args.output and args.check:
        parser.error('--output and --check are mutually exclusive')
    try:
        text = render(load_profile(args.name), args.format)
        if args.check:
            if args.check.read_text(encoding='utf-8') != text:
                parser.exit(1, f'{args.check}: stale generated profile\n')
        elif args.output:
            args.output.write_text(text, encoding='utf-8')
        else:
            print(text, end='')
    except (ValueError, OSError) as exc:
        parser.exit(1, f'profile error: {exc}\n')


if __name__ == '__main__':
    main()
