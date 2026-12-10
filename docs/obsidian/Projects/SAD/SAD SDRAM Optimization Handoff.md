# SAD SDRAM optimization handoff

Snapshot: 2026-12-10. This note records the repository state and open questions for the next planning pass. It is not an implementation approval.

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
