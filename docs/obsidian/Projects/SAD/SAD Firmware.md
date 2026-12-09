# SAD Firmware

The [Nios V application](../../../../SAD/software/app/main.c) generates stereo pairs with disparities `0`, `8`, and `39`, writes and verifies the input buffers in [SAD External SRAM](SAD%20External%20SRAM.md), and initializes the output with a sentinel. After the [accelerator](SAD%20Accelerator.md) completes, the application checks for changed, valid records with the expected disparity and zero matching cost in the comparison region. The [system walkthrough](SAD%20System%20Walkthrough.md) shows the buffer layout and the coordinate conversion used by those checks.

The [CSR helpers](../../../../SAD/software/app/stereo_sad.h) use byte offsets from the BSP's accelerator base address `0x00230060`. The RTL sees the corresponding word indices.

| Byte offset | Word index | Meaning |
| --- | --- | --- |
| `0x00` | `0` | Write bit 0 to start. Read bits 0, 1, and 2 for `BUSY`, `DONE`, and configuration error. |
| `0x04`, `0x08`, `0x0C` | `1`, `2`, `3` | Left, right, and output base addresses. Each must be word-aligned. |
| `0x10` | `4` | Read-only device ID `0x53414431`. |
| `0x14` | `5` | Read/write scratch register. |

The helpers use an I/O fence before starting the core and before the CPU consumes completed output. The application uses the timestamp timer to limit polling. A timeout can leave the accelerator using the buffers, so the test harness stops on failure and keeps those buffers in place.
