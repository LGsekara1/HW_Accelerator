# SAD SRAM handover

**Status as of 2026-12-07.** The SRAM fix was built with Quartus Prime Lite 22.1 and verified on the connected Terasic DE2-115. The FPGA was programmed over JTAG, and the final zero-delay diagnostic was loaded and run.

## Board results

| Software delay iterations | Test A errors | Test B errors | Test C errors |
| ---: | ---: | ---: | ---: |
| 0 (default) | 0 | 0 | 0 |
| 4 | 0 | 0 | 0 |
| 16 | 0 | 0 | 0 |
| 32 | 0 | 0 | 0 |

Test A exercised immediate halfword write/read patterns at selected addresses. Test B verified 54 page boundaries at 4 KiB intervals. Test C wrote the entire `0x36000`-byte span before verifying all 110,592 halfwords. The original bitstream reproduced 15 persistent Test C mismatches at delay 32. The final bitstream also passed a separate on-board check of all four byte lanes and aligned 32-bit words, including the last word of SRAM.

## Implementation

- The original controller changed SRAM address, data drive, and write controls on the same clock edge. The replacement registers the pin controls and gives writes separate setup, strobe, and hold phases. It also gives reads time to settle before sampling. See [de2_115_sram.sv](CustomIP/de2_115_sram.sv).
- The Avalon interface is 32 bits wide and maps each word to two physical 16-bit SRAM addresses. The controller uses byte enables to select the required halves and holds `waitrequest` until the transfer completes. An intermediate design using Platform Designer's 16-bit width adapter passed Tests A–C but returned zero for the upper half of 32-bit reads. Keep the native 32-bit interface. See [de2_115_sram_hw.tcl](CustomIP/de2_115_sram_hw.tcl).
- Platform Designer uses the `sram_0` instance at byte base `0x00000000`, with a 2 MiB span. The diagnostic, stack, and heap are in on-chip memory. The diagnostic writes over the first 221,184 bytes of external SRAM, so any images or other data stored there are overwritten. See [SAD.qsys](SAD.qsys), [system.h](software/bsp/system.h), and [linker.x](software/bsp/linker.x).
- `DELAY_ITERATIONS` defaults to `0` and can be overridden at compile time. The diagnostic checks the complete span at every delay. The FPGA project defines the 50 MHz system clock in [SAD.sdc](SAD.sdc). See [main.c](software/app/main.c) and [SAD.qsf](SAD.qsf).

## Verified artifacts

| Artifact | SHA-256 |
| --- | --- |
| [SAD.sof](output_files/SAD.sof) | `8E000CFC29CE54731BB5535C4DA9C235BA99818B61772D68DD9BA80DE0DF886A` |
| [app.elf](software/app/build/Debug/app.elf) | `7B6C5F2A2FFDDC5E904089B65E22526855F3AE75AF709BEB597742DF0A842C2B` |

The [Quartus flow report](output_files/SAD.flow.rpt) records a successful full compile. The [timing summary](output_files/SAD.sta.summary) shows positive setup and hold slack for the constrained 50 MHz clock across the reported corners. The [full timing report](output_files/SAD.sta.rpt) flags incomplete setup and hold constraints. SRAM operation was verified on the connected board. End-to-end stereo disparity output was outside this diagnostic.

## Reproduce on another machine

1. Transfer the top-level `SAD/` project, including `CustomIP/`, the BSP, and the nested `niosv-stereo-block-matching-accelerator/` checkout. The parent repository reported `SAD/` as untracked when this handover was written. Include the verified binaries if the receiving machine needs to run them without rebuilding.
2. To rebuild the FPGA, use Quartus Prime Lite 22.1 with Cyclone IV device support. From `SAD/` in PowerShell, put Quartus `bin64` and `sopc_builder/bin` on `PATH` and regenerate the Platform Designer system before compiling.

   ```powershell
   $sramIp = (Resolve-Path CustomIP).Path.Replace('\', '/')
   $stereoIp = (Resolve-Path niosv-stereo-block-matching-accelerator/hardware/platform).Path.Replace('\', '/')
   qsys-generate SAD.qsys --synthesis=VERILOG ('--search-path=' + $sramIp + ',' + $stereoIp + ',$')
   quartus_sh --flow compile SAD
   ```

   On the original Windows machine, `--flow compile` resolved the project path incorrectly. The successful workaround used a staging directory containing `SAD.qpf`, `SAD.qsf`, `SAD.sdc`, and the generated `SAD/synthesis/` tree. From that directory, run `quartus_sh -t run-flow.tcl` with the following Tcl script. The staged build writes its bitstream to `output_files/SAD.sof`.

   ```tcl
   load_package flow
   project_open SAD -revision SAD
   execute_flow -compile
   project_close
   ```

3. To rebuild the diagnostic, put the Nios V tools and `riscv32-unknown-elf` toolchain on `PATH`. From `SAD/`, build the configured application with `cmake --build software/app/build/Debug --target app.elf`. After moving workspaces, configure a fresh build directory because the CMake cache stores absolute paths. The example builds at delay 32. Substitute `4` or `16`, or omit the C flags option for the zero-delay default.

   ```powershell
   $quartusInstall = 'C:/intelFPGA_lite/22.1std'  # Adjust for the receiving machine.
   $buildDir = 'software/app/build/Delay32'
   cmake -S software/app -B $buildDir -G 'Unix Makefiles' `
       "-DCMAKE_MAKE_PROGRAM=$quartusInstall/riscfree/build_tools/bin/make.exe" `
       -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_FLAGS=-DDELAY_ITERATIONS=32
   cmake --build $buildDir --target app.elf
   ```

4. Connect the DE2-115 USB-Blaster. Check the cable name with `jtagconfig` and adjust the programmer command if the identifier differs. Program the FPGA before loading the diagnostic. Run from `SAD/` with Quartus and Nios V tools on `PATH`.

   ```powershell
   quartus_pgm -c 'USB-Blaster [USB-0]' -m jtag -o 'p;output_files/SAD.sof@1'
   niosv-download -g -r software/app/build/Debug/app.elf
   juart-terminal --quit-after=10
   ```

   If you built in a fresh directory, pass that directory's `app.elf` to `niosv-download`. The expected UART output includes zero errors for each test, 54 page boundaries, 110,592 verified halfwords, and `ALL SRAM TESTS PASSED`.
