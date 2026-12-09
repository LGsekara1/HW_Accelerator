# SAD system walkthrough

The DE2-115 runs a Nios V/m application and a hardware stereo matcher at 50 MHz. The CPU puts two grayscale images in external SRAM and starts the matcher through memory-mapped registers. The matcher reads those images through its own Avalon-MM master, computes a disparity and matching cost for each complete window, and writes the results back to SRAM for the CPU to check.

```mermaid
flowchart LR
    CPU["Nios V/m firmware"] -->|"Program bases, start, poll"| ACC["Stereo SAD accelerator"]
    CPU <-->|"Input images and result checks"| SRAM["Avalon SRAM controller"]
    ACC <-->|"Packed image reads and result writes"| SRAM
    SRAM <-->|"16-bit pin bus"| CHIP["DE2-115 external SRAM"]
```

## Board project and integration

| Source | What to inspect |
| --- | --- |
| [SAD.qpf](../../../../SAD/SAD.qpf), [SAD.qsf](../../../../SAD/SAD.qsf), and [SAD.sdc](../../../../SAD/SAD.sdc) | Quartus project, Cyclone IV E device `EP4CE115F29C7`, board pin assignments, and the 20 ns system clock. |
| [SAD.qsys](../../../../SAD/SAD.qsys) | The CPU data master accesses `stereo_sad_accel_0.csr` at byte address `0x00230060`. The CPU and `stereo_sad_accel_0.memory` access `sram_0` at `0x00000000`. The system also includes on-chip memory and JTAG UART. |
| [Accelerator component Tcl](../../../../SAD/niosv-stereo-block-matching-accelerator/hardware/platform/stereo_sad_accel_hw.tcl) | Registers the synthesis and simulation source files and selects `stereo_sad_strips` as the component top. The parent `SAD.qsys` sets `IMG_W=384`, `IMG_H=288`, `K=5`, `LANES=40`, and `N=1`. |
| [SRAM controller](SAD%20External%20SRAM.md) | Translates 32-bit Avalon transfers to one or two 16-bit pin transactions with the appropriate byte enables. |

The parent `SAD/` project owns the board integration and Nios V application. The separate `SAD/niosv-stereo-block-matching-accelerator/` checkout owns the accelerator SystemVerilog, its module guides, and its simulation environment.

## From firmware to SRAM and back

1. The [firmware](SAD%20Firmware.md) generates a synthetic stereo pair, verifies the inputs in SRAM, and fills the hardware output with `0xDEADBEEF` so unwritten entries can be detected.
2. `sad_start()` checks word alignment, device ID, and `BUSY`. It programs the left, right, and output byte addresses, then issues `START`.
3. The [accelerator RTL](SAD%20Accelerator.md) loads packed rows, forms a left window and 40 shifted right windows, and chooses the disparity with the lowest sum of absolute differences. Lower disparity wins a tie.
4. The hardware writes one 32-bit record per eligible position. It reports `DONE` after the writes have been accepted. The CPU polls the status and checks the disparity, cost, and valid bit over a common interior region.

| Buffer | Byte offset from SRAM base | Layout |
| --- | --- | --- |
| Left image | `0x00000` | 384 × 288 grayscale bytes in raster order. |
| Right image | `0x1B000` | Same layout. The input reader takes four pixels per word, with the lowest x in the low byte. |
| Hardware output | `0x51000` | A 384 × 288 array of 32-bit slots. Position `(x,y)` is at `output_base + 4*(y*384+x)`. |

Each output coordinate denotes the bottom-right pixel of the comparison window. For this board configuration, the first full search ends at `(43,4)`. The RTL leaves the top four rows and the first 43 columns unwritten. An output record stores validity in bit 31, disparity in bits 18–13, and cost in bits 12–0. The existing firmware applies its own software comparison bounds and converts each window centre to the hardware coordinate by adding two to each axis.

## Build and verification references

Open `SAD/SAD.qpf` for Quartus and `SAD/SAD.qsys` for Platform Designer. The [board handover](../../../../SAD/PROGRESS.md) records the IP search paths, FPGA regeneration and compile commands, and Nios V build and JTAG steps. Its recorded on-board results cover the SRAM diagnostic. The [verification note](SAD%20Verification.md) maps that evidence and the separate RTL benches to the boundaries they exercise.
