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
