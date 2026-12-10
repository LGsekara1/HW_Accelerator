# HW Accelerator

FPGA hardware acceleration experiments and Nios V software for matrix multiplication and stereo block matching.

**On branch `sad0.2`:** connect the DE2-115 USB-Blaster and Cypress USB DEVICE cables, then run `powershell -ExecutionPolicy Bypass -File .\Test-SAD02.ps1` in this directory. [First-run requirements, VGA → HD tests and your own input pairs](SAD/niosv-stereo-block-matching-accelerator/docs/sad02-board.md).

**First SAD2 depth bench:** [verification results and Lakindu's physical acceptance checklist](SAD/niosv-stereo-block-matching-accelerator/docs/depth8-bench.md). Run `Test-SAD02Depth.ps1 -PrepareOnly` to qualify the image without hardware, then `Test-SAD02Depth.ps1` for the two-frame VGA known-answer test.

<!-- BEGIN PROJECT OVERVIEW -->
## Project overview

| Project | Quartus entry point | Purpose |
| --- | --- | --- |
| `MatMul/` | `MatMul/MatMul.qpf` | Matrix multiplication software reference and RTL scaffolding. |
| `NewCustomIP/` | `NewCustomIP/NewCustomIP.qpf` | Custom matrix accelerator IP and its Nios V application. |
| `NiosV/` | `NiosV/NiosV.qpf` | Nios V platform and software matrix multiplication baseline. |
| [SAD](SAD/README.md) | `SAD/SAD.qpf` | Stereo sum-of-absolute-differences accelerator, SRAM test, and Cypress USB DEVICE demo. |
| `Test/` | `Test/test.qpf` | Nios V matrix multiplication profiling project. |

On 2026-12-09, the DE2-115 stereo SAD accelerator returned 100 verified VGA disparity maps over USB-Blaster/JTAG with 64 disparity candidates. The local workflow reruns the dataset and refreshes the side-by-side PDF after SAD changes.

The [Cypress USB DEVICE Demo](docs/obsidian/Projects/SAD/Cypress%20USB%20DEVICE%20Demo.md) returned the same 100 verified 64-disparity maps over the native USB connection.

This repository contains the complete SAD system, including its [accelerator RTL](SAD/niosv-stereo-block-matching-accelerator/rtl); a normal clone is sufficient. Use the [SAD board profiles](SAD/niosv-stereo-block-matching-accelerator/config/README.md) to change core count, frame size, search geometry or batch capacity in one place.

On branch `sad0.2`, [SAD2 board bring-up and Nios API](docs/obsidian/Projects/SAD/SAD0.2.md) covers the packed-output accelerator and Windows entry point. The earlier [SDRAM analysis](docs/obsidian/Projects/SAD/SAD%20SDRAM%20Optimization%20Handoff.md) is background, not a measured SAD2 speedup.

For calibrated 8-bit depth rather than disparity, see [the SAD2 lookup and capture path](docs/obsidian/Projects/SAD/SAD0.2.md#depth-image). Windows supplies camera calibration once per batch; the FPGA converts each pixel.
<!-- END PROJECT OVERVIEW -->

## Project notes

In Obsidian, use **Open folder as vault** on [`docs/obsidian`](docs/obsidian) and open [Home](docs/obsidian/Home.md). The vault links each project to notes on its components. Open Graph view to explore the whole vault, or run **Open local graph** from a project note to explore its neighborhood.

- [Terasic DE2-115 manual](docs/DE2-115.PDF)
- [Nios V reference manual](docs/NiosV_ReferenceManual_683632_D856365.pdf)
- [SAD SRAM handover and board results](SAD/PROGRESS.md)

## Updating documentation

Update the affected vault notes and README explanations as part of each project change. The [project overview note](docs/obsidian/Project%20Overview.md) supplies the generated section above, and [SAD.qsys](SAD/SAD.qsys) supplies the hardware parameters and address map in the [SAD guide](SAD/README.md). Run the following from the repository root with Python 3.

```sh
python scripts/sync_docs.py
```

[Repository instructions](AGENTS.md) make this a completion step for Codex edits. GitHub Actions checks both READMEs on pull requests and refreshes their generated sections on default-branch pushes. The refresh commits only README changes and requires the branch to allow writes by GitHub Actions.
