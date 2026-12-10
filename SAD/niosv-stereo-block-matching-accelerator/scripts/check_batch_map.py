"""Compare a native board's byte disparity map with the CPU SAD reference.

This checks image content, independently of USB framing, CRC and frame IDs.
It accepts a raw .bin/.raw/.gray8 plane or a losslessly saved mode-L image.
"""
import argparse
import hashlib
from pathlib import Path
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
from frame_vectors import expected, sad_bits
from sad_profile import load_profile


def plane(path, w, h):
    if path.suffix.lower() in ('.bin', '.raw', '.gray8', '.u8'):
        data = path.read_bytes()
        if len(data) != w * h:
            raise ValueError(f'{path}: expected {w*h} raw bytes, got {len(data)}')
        return np.frombuffer(data, dtype=np.uint8).reshape(h, w)
    with Image.open(path) as im:
        if im.mode != 'L' or im.size != (w, h):
            raise ValueError(f'{path}: expected {w}x{h} mode L, got {im.size} {im.mode}')
        return np.array(im)


def check(left, right, returned, profile):
    w, h, k, lanes = (profile[key] for key in ('width', 'height', 'window', 'lanes'))
    words = expected(left, right, k, lanes)
    ref = np.full((h, w), 255, dtype=np.uint8)
    y0, x0 = k - 1, k + lanes - 2
    # Only the geometrically eligible window is written by the accelerator.
    ref[y0:, x0:] = (words[y0:, x0:] & 0x7fffffff) >> sad_bits(k)
    bad = np.flatnonzero(ref.ravel() != returned.ravel())
    if bad.size:
        y, x = divmod(int(bad[0]), w)
        raise ValueError(f'{bad.size} wrong pixels; first at ({x},{y}): got {returned[y,x]}, expected {ref[y,x]}')
    return hashlib.sha256(returned.tobytes()).hexdigest()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--profile', choices=('isp1362', 'cypress'), default='isp1362')
    for arg in ('left', 'right', 'returned'):
        p.add_argument(arg, type=Path)
    a = p.parse_args()
    try:
        profile = load_profile(a.profile)
        w, h = profile['width'], profile['height']
        digest = check(*(plane(path, w, h) for path in (a.left, a.right, a.returned)), profile)
    except (OSError, ValueError) as e:
        p.exit(1, f'FAIL: {e}\n')
    print(f'PASS all {w*h} disparity bytes including border; sha256={digest}')


if __name__ == '__main__':
    main()
