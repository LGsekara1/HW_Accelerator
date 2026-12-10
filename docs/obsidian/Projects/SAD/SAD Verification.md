# SAD Verification

| Boundary | What to read |
| --- | --- |
| DE2-115 SRAM pins and Avalon bridge | The [board handover](../../../../SAD/PROGRESS.md) records the 2026-12-07 SRAM diagnostic, including zero errors in tests A–C at each tested delay and a separate check of the four byte lanes and aligned words. |
| Accelerator modules and controller | The [nested verification guide](../../../../SAD/niosv-stereo-block-matching-accelerator/docs/verification.md) describes historical simulation results. The self-checking [frame controller bench](../../../../SAD/niosv-stereo-block-matching-accelerator/tests/rtl/tb_stereo_sad_accel.sv) checks raster-ordered writes, stalls, and completion. With Icarus Verilog available, run `python scripts/run_tests.py --suite accel` from the nested checkout root. |
| Nios V and external SRAM through the full SAD datapath | The current [SAD firmware](SAD%20Firmware.md) defines the synthetic disparity checks. The dated SRAM handover covers SRAM diagnostics. A run of the full harness produces its own UART verdict. |

The [system walkthrough](SAD%20System%20Walkthrough.md) identifies the board configuration. The [accelerator walkthrough](SAD%20Accelerator.md) follows the SystemVerilog alongside the test benches. The separate accelerator checkout also contains USB system tests under `tests/usb_system/`.

## SAD1 profile regression

At the pinned accelerator revision `9c01da4`, [CI passed all 164 RTL cases](https://github.com/Chippy1520/niosv-stereo-block-matching-accelerator/actions/runs/48503978027). Locally, the 600-second process limit stopped the 640-pixel-wide, 32-lane packed datapath simulation after 95 earlier cases had passed. Rebuilding and running that case with CI's 1,800-second limit took 831 seconds and checked 23,936 outputs in 57,574 simulated cycles. The complete resumed local run matched CI's per-case results in order without changing RTL, stimulus or assertions. These are simulator results, not FPGA timing measurements.

To reproduce just that case from the nested checkout, run `python scripts/run_tests.py --suite datapath --case 11:8:640:32 --timeout 1800`.

## Interiors 100 hardware capture

On 2026-12-09, the DE2-115 processed all 100 pairs from the [Interiors 100 release](https://github.com/Chippy1520/niosv-stereo-block-matching-accelerator/releases/tag/interiors-100-v1). The host sent each pair over USB-Blaster/JTAG and placed the returned 599×470 disparity region at `(41, 10)` in a 640×480 raster. Every full raster matched the release reference byte-for-byte. The median JTAG transaction was 6.645 seconds, including image upload and map download.

The local archive is `SAD/niosv-stereo-block-matching-accelerator/build/interiors-100-v1/interiors-100-jtag-disparity-maps.zip`. It contains the disparity rasters, preview images, per-frame timing, and the capture receipt.

## 64-disparity JTAG profile

The DE2-115 lab board uses a **Cypress CY7C67200** USB controller. The JTAG build uses the USB-Blaster programming connection and defaults to one 64-lane strip at 640×480. The board returned the correct disparities for every pixel in the 567×470 valid region on both the 47- and 63-pixel shift tests. Interiors pair 060 matched a 64-disparity CPU reference across the entire valid region, including 292 disparities above 31. The original Interiors 100 capture used the 32-lane profile. [Cypress CY7C67200 datasheet](https://datasheet.octopart.com/CY7C67200-48BAXI-Cypress-Semiconductor-datasheet-17271694.pdf)

The 64-disparity run also passed all 100 Interiors pairs. Each valid pixel matched the CPU reference. Run `python scripts/interiors_jtag.py --rebuild` from the nested accelerator checkout after a SAD update. The current PDF is `build/interiors-100-v1/reports/latest-64.pdf` in that checkout. [Local capture workflow](../../../../SAD/niosv-stereo-block-matching-accelerator/docs/usb-handoff.md#refresh-the-interiors-100-pdf-locally)
