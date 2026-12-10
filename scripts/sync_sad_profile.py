"""Sync the legacy SRAM Platform Designer source and its bring-up application."""
import argparse
from pathlib import Path
import re
import sys
from xml.parsers import expat

ROOT = Path(__file__).resolve().parents[1]
NESTED = ROOT / 'SAD/niosv-stereo-block-matching-accelerator'
PARAMS = {'IMG_W': 'width', 'IMG_H': 'height', 'N': 'cores', 'K': 'window', 'LANES': 'lanes'}


def qsys_bytes(data, profile):
    # Expat identifies real elements (not comments or CDATA); byte offsets let us
    # replace only the numeric attribute contents, preserving all other bytes.
    parser = expat.ParserCreate()
    stack = []
    modules = 0
    changes = {}

    def start(tag, attrs):
        nonlocal modules
        target = tag == 'module' and attrs.get('name') == 'stereo_sad_accel_0'
        if target:
            modules += 1
            if attrs.get('kind') != 'stereo_sad_accel':
                raise ValueError('wrong component kind for stereo_sad_accel_0')
        if stack and stack[-1] and tag == 'parameter' and attrs.get('name') in PARAMS:
            name = attrs['name']
            begin = parser.CurrentByteIndex
            m = re.search(rb'''\svalue\s*=\s*(["'])([0-9]+)\1''', data[begin:data.index(b'>', begin)])
            if not m or name in changes:
                raise ValueError(f'expected exactly one numeric value for {name}')
            changes[name] = (begin + m.start(2), begin + m.end(2), str(profile[PARAMS[name]]).encode())
        stack.append(target)

    parser.StartElementHandler = start
    parser.EndElementHandler = lambda tag: stack.pop()
    parser.Parse(data, True)
    if modules != 1 or changes.keys() != PARAMS.keys():
        raise ValueError('expected exactly one stereo_sad_accel_0 with IMG_W, IMG_H, N, K, LANES')
    for start, end, value in sorted(changes.values(), reverse=True):
        data = data[:start] + value + data[end:]
    return data


RECORD = '''
/* Legacy SRAM result word: valid at bit 31, then zero padding, disparity, cost. */
#define HW_VALID_MASK       (1UL << 31)
#define HW_SAD_MASK         ((1UL << SAD_COST_BITS) - 1UL)
#define HW_DISPARITY_SHIFT  SAD_COST_BITS
#define HW_DISPARITY_MASK   ((1UL << SAD_DISP_BITS) - 1UL)
'''


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--check', action='store_true', help='report stale outputs without writing them')
    cli.add_argument('--qsys', type=Path, default=ROOT / 'SAD/SAD.qsys')
    cli.add_argument('--header', type=Path, default=ROOT / 'SAD/software/app/sad_profile.h')
    args = cli.parse_args()
    sys.dont_write_bytecode = True  # Never write into the nested checkout.
    sys.path.insert(0, str(NESTED / 'scripts'))
    try:
        from sad_profile import load_profile, render
        # The shared loader checks the parent-specific seven-byte/pixel SRAM
        # layout, single-pair limit, word-aligned width and nonempty crop.
        profile = load_profile('parent-sram')
        qsys = args.qsys.read_bytes()
        updated = qsys_bytes(qsys, profile)
        header = render(profile, 'c').rstrip() + '\n' + RECORD
        stale = []
        if updated != qsys:
            stale.append((args.qsys, updated))
        if not args.header.exists() or args.header.read_text(encoding='utf-8') != header:
            stale.append((args.header, header.encode('utf-8')))
        for path, data in stale:
            if args.check:
                print(f'stale: {path}', file=sys.stderr)
            else:
                path.write_bytes(data)
                print(f'updated: {path}')
        return int(args.check and bool(stale))
    except (ImportError, OSError, ValueError, expat.ExpatError) as e:
        cli.exit(2, f'parent-sram: {e}\n')


if __name__ == '__main__':
    sys.exit(main())
