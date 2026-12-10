# SAD SDRAM optimization handoff

**Planning result, 2026-12-10:** Keep the input library in SDRAM. Test real eight-word SDRAM bursts first, initially with the packed outputs also in SDRAM. Use external SRAM for output slots only if separating read/write traffic proves necessary and its bridge can sustain the required rate. Do not copy inputs to SRAM as a prerequisite for matching. This is a decision for the board owner, not a new board profile or a verified bitstream.

## What was verified

- Parent `c038264` pins the nested repository to `35922ac`. On that pin, Quartus 22.1 `NATIVE_USB_CONTROLLER=cypress bash hardware/de2_native/build.sh --generate` passed the generated-map check: **10 Avalon connections**, 50 MHz, VGA, one strip, 64 disparities. Only `sad.memory` reaches SDRAM; the native top has no external SRAM path. The separate parent `SAD/SAD.qsys` is not this system.
- Upstream [merge `a6b7fea`](https://github.com/Chippy1520/niosv-stereo-block-matching-accelerator/commit/a6b7fea46770df91d3d3f27270c8b2b9332049bb) supplies the SAD2 core, burst ports, packed byte layout and tests. It did **not** change the native board Tcl, SDRAM controller or Nios batch driver. Five burst-scoreboard geometries passed at that revision in a detached test checkout. `e8797fd` was not resolvable in either named GitHub repository; do not treat a 13-link map, SOF or timing claim as evidence without the matching source and receipts.
- The pin-level [SDRAM test](../../../../SAD/niosv-stereo-block-matching-accelerator/tests/usb_system/tb_board_sdr.sv) measured **8 clocks/read and 7 clocks/write** as the minimum spacing between accepted full-word commands in saturated single-direction streams. It checked BL1/CL3 setup, byte masking, addressing, readback and recurring refresh. These are service intervals, not first-word latency or a board bandwidth guarantee. The RTL uses ACT then one READ/WRITE with auto-precharge per word. Merely inserting an Avalon burst adapter cannot amortize those pin commands.
- The [SRAM service test](../../../../SAD/tests/tb_sram_word_service.sv) measured **9 clocks/32-bit word** on both reads and writes on the existing parent x16 bridge. It wrote and read back 32 consecutive words and checked both halfword write pulses before each accepted word. These are RTL pin-model results, not electrical timing or measurements of a proposed faster bridge.
- The pinned host and wire unit tests passed (6 + 2). The [Cypress demo](../../../../SAD/niosv-stereo-block-matching-accelerator/docs/cypress-demo.md) separately records a historical **69.2 ms median** device-observed SAD time, and **0.81 maps/s** during USB result delivery. Neither is a fresh board run. `jtagconfig` reported no JTAG hardware in this investigation.

## Cost and decision at VGA

**Full-frame sensitivity test, not a board prediction.** We ran the upstream [frame bench](https://github.com/Chippy1520/niosv-stereo-block-matching-accelerator/blob/a6b7fea/tests/perf/tb_burst_frame.sv) twice on Interiors-100 pair 000, 640×480, K=11, 64 disparities. Both runs matched all 307,200 reference bytes and transferred 19,200 eight-word reads and 9,600 eight-word writes. With independent modeled ports, first read data after 8 clocks and a final write response after 3 clocks, changing only the write opportunity from every 4 clocks to every 9 changed START-to-commit from **346,112 clocks (6.922 ms)** to **691,363 (13.827 ms)**. The former is not a result for shared SDRAM; the latter is a service-rate sensitivity run, not a simulation of the SRAM controller connected to the accelerator. To repeat in an isolated `a6b7fea` checkout, run `python scripts/run_burst_frame.py --sim verilator --lanes 64 --photos LEFT_000.png RIGHT_000.png --write-period 4 --out-dir build/p4`, then use `--write-period 9 --out-dir build/p9` on the same images.

Each eye is 307,200 bytes. At K=11, 64 disparities, the valid crop starts at `(73,10)`; SAD1 writes 266,490 valid **32-bit records**, not 307,200 bytes. SAD2 writes the entire map as 76,800 words, including its invalid border. Both need 153,600 input words per pair. At 50 MHz the SAD1 SDRAM word counts at minimum steady-state rates account for about **61.88 ms** of service before refresh, arbitration and other gaps. This is an estimate, not a measured frame time. SAD2 using the same serialized BL1 service would still need about **35.33 ms** of memory service even with packing.

| Approach | Cost or decisive constraint | Decision |
| --- | --- | --- |
| SAD2, burst SDRAM for inputs **and** packed output | 230,400 data beats per pair on one shared bus. To finish in 450,000 clocks, average at most **1.95 clocks/beat**, including command overhead, turnarounds, refresh and arbitration. Current board BL1 cannot do this. | **First experiment.** Retain the known pinout. Replay mixed reads/writes with competing CPU traffic before fitting. A separate read-only benchmark is not enough. |
| SDRAM burst inputs, two packed output slots in external SRAM | 614,400 bytes of the 2 MiB SRAM. Independent ports allow read/write overlap, but output alone would take about **13.82 ms** at the measured 9 clocks/word. The split must average **≤5.86 clocks/output word**, and SDRAM ≤2.93 clocks/input word, even before allowing for startup. | Fallback if shared-bus contention dominates. Requires a faster, timed x16 bridge, real pins and non-posted completion. The old SRAM block is not a drop-in solution for 9 ms. |
| Stage a whole input pair in SRAM | 614,400 bytes per pair; all 100 pairs need 61,440,000 bytes. Copying one pair costs 153,600 SDRAM reads + 153,600 SRAM writes; matching adds another 153,600 SRAM reads. At 9 clocks/word the **two SRAM passes alone cost ~55.30 ms** before outputs. Even a DMA cannot overlap both passes on the same single-port SRAM. | Do not use as the default. Pre-staging before START moves the cost; include it in batch throughput. |
| Stage external SRAM rows/stripes | Two eyes × 640 bytes × 12 rows = 15,360 bytes; a double buffer of that size is 30,720 bytes. Less capacity, but virtually the same extra transfers, plus halo copies if stripes overlap. The on-chip circular banks already reuse rows across windows. | Consider only if a measured locality or multi-consumer benefit pays for the copy. This is not the on-chip M9K prefetch already implemented by SAD2. |

## Gates after an approach is selected

1. Keep SAD1 reproducible. Add an explicit opt-in profile for the selected design. Pin both repositories, record the official Cypress PCD hash used for an actual firmware build, and keep the Cypress setup at VGA, K=11, N=1, LANES=64. Never silently accept the SAD1 ID with the SAD2 byte ABI.
2. **Before fitting:** qualify the burst slave at both Avalon and SDRAM pins. Count accepted commands, data beats, ACT/READ/WRITE/PRE/REF commands, first-beat latency and full burst duration. Check CPU single-word/masked accesses, all start alignments, 1–8-word requests, 4 KiB/physical-row ends and SDRAM burst wrap; verify data exactly once and in order. Test refresh, read/write turnarounds and competing CPU traffic. Measure whole-frame service, not just peak beats. If 450,000 clocks is already impossible, stop or choose the split rather than fitting an unpromising design.
3. **Integration:** assert actual `.sopcinfo` masters, slaves, burst widths, byte/word address units and separate address views; inspect generated adapters for downsizing. Require one write response per burst after the last physical write and hold/recovery, never on enqueue. Use packed map bytes, two output slots, and unchanged SAB1 on USB. Test 3 pairs with ACK(0) withheld: job 1 may complete, but job 2 must not overwrite slot 0. Test final-response withholding, reset and wrong-ID rejection. Compare all 307,200 bytes to a 64-disparity reference including `0xff` borders.
4. **Board acceptance:** pass Quartus map/fit/STA, verify 50 MHz setup/hold and external I/O timing; then use the matching DE2-115, USB-Blaster for configuration and Cypress USB DEVICE for data. Time accepted cold START through final *physical* commit; report worst case alone and while transmitting the prior map over the 100-pair batch. Log USB upload, MAP and ACK times separately. The 450,000-clock (9 ms) figure is a target, not a result. Do not replace the known-good image or publish a new board performance number without these gates.

### Reproduce the controller probes

From the `HW_Accelerator` root, use a temporary output directory. The source is included in a normal clone. Requires Icarus and Verilator 5 with a C++ toolchain:

```sh
t=$(mktemp -d)
s=SAD/niosv-stereo-block-matching-accelerator
iverilog -g2012 -s tb_board_sdr -o "$t/sdr.vvp" "$s/hardware/de2_usb/board_sdr.sv" "$s/tests/usb_system/tb_board_sdr.sv" && vvp "$t/sdr.vvp"
verilator --binary --timing -Wno-fatal --Mdir "$t/obj" --top-module tb_sram_word_service SAD/CustomIP/de2_115_sram.sv SAD/tests/tb_sram_word_service.sv && "$t/obj/Vtb_sram_word_service"
```

The sections below preserve the original handoff and its historical observations. References to a separate nested checkout describe the old layout, not a setup step for the current system.

## Goal

Investigate the SAD runtime cost attributed to SDRAM transactions (reported as about seven cycles per read/write), in this order:

1. Determine whether burst-capable SDRAM reads/writes can reduce transaction overhead.
2. Determine whether staging image data in SRAM, instead of reading it directly from SDRAM during SAD, is worthwhile.

First return a plan with evidence, costs, risks, and validation gates. Do not implement or program hardware until the user chooses an approach.

## Repository boundaries and current source state

- The parent project uses `SAD/SAD.qsys` for its separate 384x288 SRAM board design. It is not the Platform Designer source for the nested SDRAM demo.
- The nested accelerator checkout is a separate repository. At the last inspection it was on `main` at `35922ac` (`Add verified Cypress USB DEVICE stereo batch demo`).
- The nested board systems are generated from Tcl. The Cypress native system is defined in [native system.tcl](../../../../SAD/niosv-stereo-block-matching-accelerator/hardware/de2_native/system.tcl) and built by [build.sh](../../../../SAD/niosv-stereo-block-matching-accelerator/hardware/de2_native/build.sh). Its current source configures 640x480, K=11, and Cypress N=1/LANES=64. `hardware/de2_usb/system.tcl` also hardcodes 640x480.
- The current SAD1 [`stereo_sad_accel`](../../../../SAD/niosv-stereo-block-matching-accelerator/rtl/stereo_sad_accel.sv) exposes one simple Avalon-MM memory master for both reads and writes; it has no burst-count port. The custom [board SDRAM controller](../../../../SAD/niosv-stereo-block-matching-accelerator/hardware/de2_usb/board_sdr.sv) is a single-word BL1 controller.
- The last attempted command set `NATIVE_SAD_PROFILE=sad2` and `SAD2_BOARD_ROOT`, but the checked-in `build.sh` does not read either variable. Its Qsys generation and map check passed for the existing SAD1 system (`sad.memory` to SDRAM; 10 Avalon connections). It then failed because `CYPRESS_PCD` still pointed to the literal `C:/path/to/pcd_asm.h`. The failure occurred before Quartus map/fit/assembly; this attempt produced no new SOF.
- A local SAD2 description exists under the ignored `build/sad2-sdram/` directory. It describes a split-memory experiment, but it is not tracked source and its claimed 13-connection map and board results do not match the current checked-in build script. Reconcile its source changes and evidence before treating those claims as current. It cites upstream revisions `a6b7fea` and `e8797fd`; verify those revisions and their contents before relying on them.

## 1080p status

The generic RTL supports parameterized image dimensions. With `N=1` it scans the full frame row by row using circular row buffers; with `N>1`, [`stereo_sad_strips`](../../../../SAD/niosv-stereo-block-matching-accelerator/rtl/stereo_sad_strips.sv) assigns full-width horizontal row bands to cores, with overlapping input rows for window context. This is row-strip processing, not 2D tiling.

The 1920x1080 measurements in [resolution-timing.md](../../../../SAD/niosv-stereo-block-matching-accelerator/docs/resolution-timing.md) are Verilator/model results, not board measurements. N=3 was fastest among the tested N=1..4 configurations (61.716 ms ready / 96.641 ms delayed at the modeled 50 MHz). The active board Tcl remains VGA.

## Worktree state to preserve

At the last inspection, the nested checkout also contained untracked `board-test-01/` images and receipt data plus `hardware/de2_usb/.qsys_edit/` preferences. They were not included in this handoff commit: the images/receipt are test data and `.qsys_edit` is editor state. The SAD2 files under `build/` are ignored as build output. Recheck status before further work.

## Recommended next steps

1. Find or reconstruct the actual SAD2 source changes; compare them with the current tracked SAD1 source. Do not assume setting the two profile environment variables selects SAD2.
2. Trace the memory transaction path and quantify command latency versus sustained transfer rate. Check burst support at the accelerator, interconnect/adapters, and SDRAM controller boundaries.
3. Independently estimate SRAM staging options (full frame versus row/stripe buffers), capacity, copy overhead, bandwidth, and arbitration. Keep board SRAM distinct from FPGA on-chip RAM.
4. Propose a plan and decision table before editing. Include RTL and bus-level tests, generated-map checks, Quartus fit/timing, and separate board validation.
5. If building the existing Cypress profile, use the actual Terasic v3.0.6 `pcd_asm.h` path documented in [cypress-demo.md](../../../../SAD/niosv-stereo-block-matching-accelerator/docs/cypress-demo.md); the build validates its contents and hash.

Follow the repository rules in [AGENTS.md](../../../../AGENTS.md). Keep the nested checkout separate, preserve existing tool/project paths, and update relevant documentation and generated README content only when implementing an approved change.
