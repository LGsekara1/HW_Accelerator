"""Host-only driver/MMIO and SAB1 contract tests; no board or vendor payload needed."""
import os
from pathlib import Path
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent


def main():
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / 'test.exe'
        cc = [os.environ.get('CC', 'gcc'), '-std=c11', '-O2', '-Wall', '-Wextra', '-Werror']
        subprocess.run([*cc, '-DSAD_WIDTH=13', '-DSAD_HEIGHT=5', '-DSAD_WINDOW=3', '-DSAD_LANES=5',
                        HERE/'test_sad2_api.c', '-o', exe], check=True)
        subprocess.run([exe], check=True)
        print('PASS SAD2 geometry/padding, ranges, overlap, CSRs and bounded waits')
        subprocess.run([*cc, '-DSAD2_NATIVE=1', '-DSAD_WIDTH=80', '-DSAD_HEIGHT=9', '-DSAD_WINDOW=3',
                        '-DSAD_LANES=5', '-DSAD_CORES=1', '-DSAD_MAX_PAIRS=3', '-DSAD_COST_BITS=12',
                        '-DSAD_DISP_BITS=3', HERE/'batch.c', HERE/'test_sad2_engine.c', '-o', exe], check=True)
        subprocess.run([exe], check=True)
        print('PASS SAD2 INFO identity/geometry, command order, CRC, packed maps, ACK and slot reuse')


if __name__ == '__main__':
    main()
