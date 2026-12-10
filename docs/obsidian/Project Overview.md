# Project overview

| Project | Quartus entry point | Purpose |
| --- | --- | --- |
| `MatMul/` | `MatMul/MatMul.qpf` | Matrix multiplication software reference and RTL scaffolding. |
| `NewCustomIP/` | `NewCustomIP/NewCustomIP.qpf` | Custom matrix accelerator IP and its Nios V application. |
| `NiosV/` | `NiosV/NiosV.qpf` | Nios V platform and software matrix multiplication baseline. |
| [SAD](../../SAD/README.md) | `SAD/SAD.qpf` | Stereo sum-of-absolute-differences accelerator, SRAM test, and Cypress USB DEVICE demo. |
| `Test/` | `Test/test.qpf` | Nios V matrix multiplication profiling project. |

On 2026-12-09, the DE2-115 stereo SAD accelerator returned 100 verified VGA disparity maps over USB-Blaster/JTAG with 64 disparity candidates. The local workflow reruns the dataset and refreshes the side-by-side PDF after SAD changes.

The [Cypress USB DEVICE Demo](Projects/SAD/Cypress%20USB%20DEVICE%20Demo.md) returned the same 100 verified 64-disparity maps over the native USB connection.

This repository contains the complete SAD system, including its [accelerator RTL](../../SAD/niosv-stereo-block-matching-accelerator/rtl); a normal clone is sufficient. Use the [SAD board profiles](../../SAD/niosv-stereo-block-matching-accelerator/config/README.md) to change core count, frame size, search geometry or batch capacity in one place.

On branch `sad0.2`, [SAD2 board bring-up and Nios API](Projects/SAD/SAD0.2.md) covers the packed-output accelerator and Windows entry point. The earlier [SDRAM analysis](Projects/SAD/SAD%20SDRAM%20Optimization%20Handoff.md) is background, not a measured SAD2 speedup.

For calibrated 8-bit depth rather than disparity, see [the SAD2 lookup and capture path](Projects/SAD/SAD0.2.md#depth-image). Windows supplies camera calibration once per batch; the FPGA converts each pixel.
