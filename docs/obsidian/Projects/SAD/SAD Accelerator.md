# SAD Accelerator

The [SAD system walkthrough](SAD%20System%20Walkthrough.md) shows how the CPU, accelerator, and SRAM fit together. The [Platform Designer component](../../../../SAD/niosv-stereo-block-matching-accelerator/hardware/platform/stereo_sad_accel_hw.tcl) starts the RTL reading path at `stereo_sad_strips.sv` in the nested checkout.

For the current SDRAM-performance investigation, see the [SAD SDRAM optimization handoff](SAD%20SDRAM%20Optimization%20Handoff.md). It distinguishes the parameterized row-strip simulations from the VGA board profile and records the SAD2 integration gap.

## SystemVerilog hierarchy

| RTL source | What the code does |
| --- | --- |
| [stereo_sad_strips.sv](../../../../SAD/niosv-stereo-block-matching-accelerator/rtl/stereo_sad_strips.sv) | An elaboration-time `generate` block selects a direct instance of `stereo_sad_accel` for the board's `N=1`. The multi-core branch in the source assigns horizontal row bands to several cores and arbitrates a shared memory port. |
| [stereo_sad_accel.sv](../../../../SAD/niosv-stereo-block-matching-accelerator/rtl/stereo_sad_accel.sv) | The frame controller decodes CSRs, sequences Avalon reads, rotates the row banks, scans the loaded rows, and buffers writes until the bus accepts them. |
| [stereo_sad_datapath.sv](../../../../SAD/niosv-stereo-block-matching-accelerator/rtl/stereo_sad_datapath.sv) | Joins the pixel frontend to the search backend and packs the winning cost and disparity into a 32-bit record. |
| [stereo_frontend.sv](../../../../SAD/niosv-stereo-block-matching-accelerator/rtl/stereo_frontend.sv) | Two packed circular row stores keep the recent rows. A delayed left column is broadcast to every lane, and right-column shift taps supply `R[x-d]` to lane `d`. See [SAD Pixel Frontend](SAD%20Pixel%20Frontend.md). |
| [sad_search_backend.sv](../../../../SAD/niosv-stereo-block-matching-accelerator/rtl/sad_search_backend.sv) | A `generate` loop instantiates one `sad_engine` per disparity. Coordinate tags follow the pipeline, and a registered comparator tree selects the winner. See [SAD Disparity Search](SAD%20Disparity%20Search.md). |

## Frame controller and bus timing

`stereo_sad_accel.sv` uses `always_comb` to decode the CSRs and drive memory commands from the current state. Clocked `always_ff` blocks update the controller state, addresses, counters, and result storage. Start with these two transitions from the sequential state machine.

```systemverilog
LEFT_REQ: if (!avm_waitrequest) state <= LEFT_RESP;
LEFT_RESP: if (avm_readdatavalid) begin
    left_addr <= left_addr + 4;
    state <= RIGHT_REQ;
end
```

The request is accepted when `avm_waitrequest` is low. The controller then waits for `avm_readdatavalid` to load the returned data into the left row store. The right side uses the corresponding request and response states. Once both eyes have enough rows, `SCAN` issues columns while space is available for pending results.

The result buffer tracks three positions. `reserved` advances when an eligible column enters the datapath, `produced` advances when a winner arrives, and `retired` advances when `avm_write && !avm_waitrequest`. This keeps the write address and data stable during a stall. `DRAIN` waits for acceptance of the final row write before the controller clears the row pipeline, advances, or reports frame completion. [SAD External SRAM](SAD%20External%20SRAM.md) covers the other side of that transfer.

## From one column to a disparity

For a `K × K` window ending at `(x,y)`, lane `d` accumulates `|L(x-i,y-j) - R(x-i-d,y-j)|` for `i,j` from `0` through `K-1`. `column_sad.sv` sums one column of absolute differences, and `column_sum_buffer.sv` maintains the rolling sum across `K` columns. Each new column reuses the previous history and replaces the oldest entry.

The search backend allows real taps to warm up the engines before the common border. It gates the minimum selector using `x >= K+LANES-2`, `y >= K-1`, and all lanes valid. Its `beat_tag_t` pipeline delays output eligibility, coordinates, and end-of-row alongside the arithmetic, including bubbles. The comparator tree selects the smallest cost and uses the smaller disparity when costs tie. The datapath places the winner into a record only on a valid result cycle.

The nested checkout contains the full [block-by-block schematic and code walkthrough](../../../../SAD/niosv-stereo-block-matching-accelerator/docs/paper-core-to-rtl.md), [worked pixel example](../../../../SAD/niosv-stereo-block-matching-accelerator/docs/design.md), and [module guides with SystemVerilog listings](../../../../SAD/niosv-stereo-block-matching-accelerator/docs/modules/stereo_sad_accel.md). The [verification note](SAD%20Verification.md) identifies the tests to read with the code.
