# Stereo SAD on the DE2-115

The project estimates horizontal disparity from rectified grayscale stereo pairs. Nios V/m sets up each frame, and the FPGA computes the sum of absolute differences (SAD) for every disparity candidate. The host can convert the winning pixel disparities to depth using the camera calibration.

[System architecture](#system-architecture) · [Accelerator RTL](#accelerator-rtl) · [Project bringup](#project-bringup) · [Verification](#verification)

| Board target | Frame and search | Frame storage | Operator interface |
| --- | --- | --- | --- |
| [SRAM board project](SAD.qpf) | Parameters in the Platform Designer reference below | 2 MiB external SRAM | USB-Blaster for FPGA programming and JTAG UART for the Nios V test |
| Cypress USB DEVICE demo | VGA (640 × 480), 11 × 11 window, 64 candidates (0–63), one strip | 128 MiB external SDRAM | USB-Blaster for FPGA programming and USB DEVICE for stereo pairs and disparity maps |

## System architecture

**Configuration:** change geometry in [one profile registry](niosv-stereo-block-matching-accelerator/config/sad_profiles.json). `cores` controls parallel FPGA strips, not disparity candidates (`lanes`). Native USB builds read the selected entry automatically. After a `parent-sram` edit, run `python scripts/sync_sad_profile.py` from the parent repo, regenerate the Platform Designer synthesis output, then rebuild the FPGA and Nios app. Use `python scripts/sync_sad_profile.py --check` to detect stale source parameters or app headers. [Parameter and build guide](niosv-stereo-block-matching-accelerator/config/README.md)

[SAD.qsys](SAD.qsys) defines the SRAM board system. The Nios V/m core uses separate instruction and data managers (Harvard-style access). Platform Designer connects their AXI4 interfaces to the Avalon-MM targets through the generated interconnect. Address decoding directs each request, and arbitration shares the SRAM path among managers. The CPU programs the accelerator's control and status register (CSR) slave. The accelerator's own Avalon-MM memory master moves the frame data.

```mermaid
flowchart TB
    subgraph CPU["Nios V/m"]
        I["Instruction manager"]
        D["Data manager"]
    end
    subgraph SAD["Stereo SAD accelerator"]
        C["Control and status slave"]
        M["Memory master"]
    end
    I -->|"AXI4 instruction fetch"| X["Platform Designer interconnect<br/>Decode, route, arbitrate"]
    D -->|"AXI4 loads and stores"| X
    M -->|"Avalon-MM pixel reads and result writes"| X
    X -->|"Avalon-MM"| C
    X --> R["On-chip RAM<br/>Reset vector and firmware"]
    X --> U["Debug module · timer · JTAG UART"]
    X <-->|"32-bit Avalon-MM"| SC["External SRAM controller<br/>Byte enables and waitrequest"]
    SC <-->|"16-bit pin transactions"| S["2 MiB SRAM<br/>Left plane, right plane, result slots"]
```

The diagram groups the control peripherals. The table shows which manager can reach each target. Each base is a byte address, and a dash in a manager column indicates no connection.

<!-- BEGIN SAD PLATFORM -->
**FPGA** `EP4CE115F29C7` · **Clock** 50 MHz · **SAD** 384 × 288, 5 × 5 window, 40 disparity candidates, 1 strip.

The Nios V reset target is `Onchip_Memory.s1`. The first complete search ends at `(43, 4)` in bottom-right window coordinates.

| Target | Span | Instruction base | Data base | SAD memory base |
| --- | ---: | --- | --- | --- |
| External SRAM | 2 MiB | `0x00000000` | `0x00000000` | `0x00000000` |
| On-chip RAM | 128 KiB | `0x00200000` | `0x00200000` | — |
| Debug module | 64 KiB | `0x00220000` | `0x00220000` | — |
| Timer and software interrupt | 64 B | — | `0x00230000` | — |
| JTAG UART | 8 B | — | `0x00230040` | — |
| SAD control and status | 32 B | — | `0x00230060` | — |
<!-- END SAD PLATFORM -->

The SRAM controller accepts aligned 32-bit Avalon words and uses one or two 16-bit chip transactions according to the byte enables. Its registered setup, strobe, and hold phases give the asynchronous SRAM time to respond. [SRAM RTL](CustomIP/de2_115_sram.sv) · [Component interface](CustomIP/de2_115_sram_hw.tcl)

In the SRAM test application, the two grayscale planes are consecutive from byte zero. The firmware leaves a frame-sized gap after the right plane and uses the following region as an array of 32-bit hardware records. Four input pixels occupy each 32-bit memory word, from the lowest x in the low byte. Hardware output uses the bottom-right coordinate of the SAD window. The test converts the CPU reference's window centre to that same coordinate before comparing results. [Nios V test application](software/app/main.c)

| SRAM region in the current test | Start address | Size |
| --- | --- | ---: |
| Left plane | `0x00000` | 108 KiB |
| Right plane | `0x1B000` | 108 KiB |
| Reserved gap | `0x36000` | 108 KiB |
| Hardware result records | `0x51000` | 432 KiB |
| Space beyond the test buffers | `0xBD000` | 1,292 KiB |

## Accelerator RTL

The Platform Designer component uses `stereo_sad_strips` as its wrapper. One strip connects one `stereo_sad_accel` instance directly to the CSR and memory interfaces. Multi-strip targets partition output rows, load the preceding `K − 1` rows for context, and arbitrate the shared memory bus.

```mermaid
flowchart LR
    CPU["Nios V/m"] -->|"Bases, START, status"| CSR["Avalon-MM CSR slave"]
    CSR <--> CTL["Frame controller"]
    CTL -->|"Load words, issue x/y, clear row or frame"| RB
    CTL -->|"Memory requests"| AVM["Avalon-MM memory master"]
    AVM -->|"Read responses"| CTL
    CTL -->|"Left and right load data"| RB
    subgraph FRONT["Stereo frontend"]
        RB["Packed circular row buffers<br/>One per eye"]
        RB --> LD["Left column delay"]
        RB --> RS["Right column shift<br/>One tap per disparity"]
    end
    subgraph BACK["SAD search backend"]
        E["Parallel SAD lanes<br/>Vertical sum, then horizontal rolling sum"]
        T["Coordinate and valid pipeline"]
        E --> MIN["Comparator tree"]
        T --> MIN
    end
    LD --> E
    RS --> E
    CTL --> T
    MIN --> P["Pack validity, disparity and cost"]
    P --> Q["Result ring<br/>Reserve at issue, retire on accepted write"]
    Q --> AVM
    AVM <-->|"Packed reads and result writes"| MEM["External frame memory"]
```

1. **Frame control.** The CPU writes left, right, and result bases at CSR offsets `0x04`, `0x08`, and `0x0C`, then writes START at `0x00`. The status at `0x00` reports BUSY, DONE and configuration error. The device ID at `0x10` is `0x53414431`. The controller loads packed rows, advances the scan, drains pending results, and asserts DONE after the last accepted write. `waitrequest` holds requests and `readdatavalid` identifies returned data. [Firmware CSR API](software/app/stereo_sad.h) · [Controller RTL][controller]
2. **Pixel frontend.** Packed circular buffers maintain the most recent `K` rows plus a spare write bank. The left delay aligns one column with the right shift bank, which supplies `R[x − d]` for each lane `d`. Synchronous row reads, reordering, and boundary validity are part of the frontend. [Frontend RTL][frontend]
3. **Parallel search.** Each lane sums `K` absolute differences down the aligned columns, then accumulates the last `K` column sums for the `K × K` window. The comparator tree chooses the minimum SAD and breaks ties toward the smaller disparity. Coordinates and validity travel alongside the scores. [SAD lane RTL][engine] · [Search backend RTL][backend]
4. **Results.** The datapath packs validity at bit 31, followed by parameter-sized disparity and cost fields. A result slot is reserved when an eligible column is issued, filled when the winner arrives, and freed when Avalon accepts its write. This preserves order under memory stalls. The unwritten top and left border comes from the window and disparity warm-up. [Datapath RTL][datapath] · [Module guides][design]

## Cypress USB DEVICE demo architecture

The Cypress image boots the batch firmware from 64 KiB of on-chip FPGA RAM. The board's CY7C67200 handles full-speed USB DEVICE and connects through its parallel host-port interface (HPI). In the batch image, the CPU accesses the SAD CSR at `0x00010000` and the HPI bridge at `0x00012000`. The CPU and accelerator share external SDRAM at `0x08000000`.

```mermaid
flowchart LR
    subgraph PC["Windows PC"]
        TERM["PowerShell launcher and batch client"]
        BROWSER["Browser preview · live.html"]
    end
    subgraph BOARD["DE2-115"]
        BLASTER["USB-Blaster / JTAG"]
        USB["Cypress CY7C67200 · USB DEVICE"]
        subgraph FPGA["Cyclone IV FPGA"]
            CFG["FPGA configuration"]
            HPI["Avalon-to-HPI bridge"]
            CPU["Nios V/m · batch firmware"]
            SAD["One-strip SAD · 64 candidates"]
            SD["SDRAM controller"]
        end
        RAM["128 MiB SDRAM<br/>100 input pairs and two result slots"]
    end
    TERM -->|"SOF programming over USB-Blaster"| BLASTER --> CFG
    TERM <-->|"Stereo planes in · disparity maps out"| USB
    USB <--> HPI <--> CPU
    CPU -->|"START and status"| SAD
    CPU <-->|"Preload and pack results"| SD
    SAD <-->|"Frame memory master"| SD
    SD <--> RAM
    TERM -->|"Update latest.png as maps arrive"| BROWSER
```

The host loads all requested left/right planes before RUN. The scheduler holds the input library in SDRAM and alternates two 32-bit result slots so the next pair can run while the previous map is sent. Each returned VGA map is one byte per pixel. The valid crop starts at `(73, 10)`, values 0–63 represent disparities in pixels, and `255` marks the masked border. The host checks message CRCs and acknowledges each saved map. [Cypress runbook][cypress] · [SAB1 protocol][protocol]

## Project bringup

### 1. Clone and install tools

Use Windows, Git for Windows with Git Bash, Python 3, CMake, Quartus Prime Lite **22.1std build 915** with Cyclone IV support, and the matching RiscFree RISC-V toolchain and Nios V tools. Install the Quartus USB-Blaster driver and make sure Nios V IP synthesis is enabled for your installation. [Quartus 22.1 downloads](https://www.altera.com/downloads/fpga-development-tools/quartus-prime-lite-edition-design-software-version-22-1-windows)

```powershell
git clone https://github.com/LGsekara1/HW_Accelerator.git
Set-Location HW_Accelerator
git submodule update --init -- SAD/niosv-stereo-block-matching-accelerator

# Use the verified Cypress milestone in a fresh accelerator checkout.
git -C SAD/niosv-stereo-block-matching-accelerator fetch origin 35922ac6dcee343fabf3e58f4e7e25a704928deb
git -C SAD/niosv-stereo-block-matching-accelerator checkout --detach 35922ac6dcee343fabf3e58f4e7e25a704928deb

$install = 'C:/intelFPGA_lite/22.1std'  # Change if installed elsewhere.
$q = "$install/quartus"
$env:QUARTUS_ROOTDIR = $q
$env:Path = "$q/bin64;$q/sopc_builder/bin;$install/niosv/bin;$install/riscfree/toolchain/riscv32-unknown-elf/bin;$env:Path"
```

The superproject records its accelerator checkout as a Git submodule. The explicit Cypress revision also supplies the RTL component for the SRAM build.

### 2. Build and test the SRAM board project

Run from the root of `HW_Accelerator` in PowerShell. Generate and compile the Quartus project in a fresh staging directory so the build can regenerate the Platform Designer HDL.

```powershell
$sad = (Resolve-Path SAD).Path
$work = (New-Item -ItemType Directory (Join-Path $env:TEMP ('sad-bringup-' + [guid]::NewGuid().ToString('N').Substring(0,8)))).FullName
Copy-Item -LiteralPath "$sad/SAD.qpf","$sad/SAD.qsf","$sad/SAD.sdc","$sad/SAD.qsys" -Destination $work
$sram = "$sad/CustomIP".Replace('\','/')
$rtl = "$sad/niosv-stereo-block-matching-accelerator/hardware/platform".Replace('\','/')
Push-Location $work
try {
    qsys-generate SAD.qsys --synthesis=VERILOG ('--search-path=' + $sram + ',' + $rtl + ',$')
    if ($LASTEXITCODE -ne 0) { throw 'Platform Designer generation failed.' }
@'
load_package flow
project_open SAD -revision SAD
execute_flow -compile
project_close
'@ | Set-Content -Encoding ascii run-flow.tcl
    quartus_sh -t run-flow.tcl
    if ($LASTEXITCODE -ne 0) { throw 'Quartus compile failed.' }
} finally {
    Pop-Location
}
$sof = Join-Path $work 'output_files/SAD.sof'
```

Check the Quartus fit and timing reports under `$work/output_files`. Build the Nios V test and the checked-in BSP into a new CMake directory. If you change the Platform Designer address map or peripherals, regenerate the BSP from the new `SAD.sopcinfo` in the Nios V BSP Editor before rebuilding the application.

```powershell
$appBuild = Join-Path $work 'app-build'
cmake -S SAD/software/app -B $appBuild -G 'Unix Makefiles' "-DCMAKE_MAKE_PROGRAM=$install/riscfree/build_tools/bin/make.exe" -DCMAKE_BUILD_TYPE=Debug
if ($LASTEXITCODE -ne 0) { throw 'Nios V application configuration failed.' }
cmake --build $appBuild --target app.elf
if ($LASTEXITCODE -ne 0) { throw 'Nios V application build failed.' }

jtagconfig
quartus_pgm -c 'USB-Blaster [USB-0]' -m jtag -o "p;$sof@1"
if ($LASTEXITCODE -ne 0) { throw 'FPGA programming failed.' }
niosv-download -g -r (Join-Path $appBuild 'app.elf')
if ($LASTEXITCODE -ne 0) { throw 'Nios V application download failed.' }
juart-terminal
```

Power the board in RUN mode and adjust the cable name to match `jtagconfig`. The current application tests synthetic disparities 0, 8, and 39. A successful run prints `ALL HARDWARE SAD TESTS PASSED`. [SRAM timing and diagnostic handover](PROGRESS.md)

### 3. Build the Cypress image and run Interiors 100

Use a DE2-115 fitted with the **Cypress CY7C67200**. Get the Cypress edition of the [Terasic System CD](https://download.terasic.com/downloads/cd-rom/de2-115/CD-ROM_Cypress_USB/) v3.0.6. Extract `DE2_115_demonstrations/DE2_115_USB_DEVICE/HW/software/usb_device/cy7c67200_device/pcd_asm.h`. The build validates this local vendor file and embeds the Nios V batch firmware in reset RAM.

From the accelerator checkout in **Git Bash**, run:

```bash
export QUARTUS_ROOTDIR='C:/intelFPGA_lite/22.1std/quartus'
export NATIVE_USB_CONTROLLER=cypress
export CYPRESS_PCD='C:/path/to/extracted/pcd_asm.h'
bash hardware/de2_native/build.sh --compile
```

Download `Interiors-100-FPGA.zip` from the [Interiors 100 release](https://github.com/Chippy1520/niosv-stereo-block-matching-accelerator/releases/tag/interiors-100-v1). From the root of `HW_Accelerator` in PowerShell, extract it and install the client:

```powershell
Set-Location SAD/niosv-stereo-block-matching-accelerator
$dataset = "$HOME/Downloads/Interiors-100-FPGA.zip"
Expand-Archive -LiteralPath $dataset -DestinationPath 'build/interiors-100-v1/inputs'
python -m pip install -r host/windows/requirements.txt
```

Connect both cables with the board powered in RUN mode. For the first run on a new PC, program the newly built `output_files/de2_native.sof` through USB-Blaster so the Cypress device enumerates. Verify the exact USB DEVICE instance and service in PowerShell:

```powershell
$sof = (Resolve-Path 'build/native/cypress-XXXXXX/output_files/de2_native.sof').Path
jtagconfig
quartus_pgm -c 'USB-Blaster [USB-0]' -m jtag -o "p;$sof@1"
if ($LASTEXITCODE -ne 0) { throw 'FPGA programming failed.' }
Start-Sleep -Seconds 2
$instance = 'USB\VID_09FB&PID_0DE2\Terasic_Technologies_Inc.'
pnputil /enum-devices /connected /instanceid $instance /services
```

Replace `cypress-XXXXXX` with the actual build directory printed in Git Bash. If Windows has no matching driver, use [Zadig](https://zadig.akeo.ie/) to bind **WinUSB** to the enumerated `09FB:0DE2` USB DEVICE instance. Use **Options → List All Devices** and verify which entry disappears when you disconnect the **USB DEVICE** cable if the display name is ambiguous. The programming cable keeps its Quartus USB-Blaster driver. Reconnect USB DEVICE and confirm `Service: WinUSB`.

Start the verified demo from the accelerator checkout in PowerShell:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts/cypress_demo.ps1 -Sof $sof
```

Open the printed `live.html` in a browser. The first map appears after all pairs upload. The output directory contains numbered raw disparity maps and PNG previews, `latest.png`, `telemetry.csv`, and `complete.json` after the final acknowledgment. Use `-Limit 1` for a smoke test. For recovery after a timeout or disconnect, rerun the launcher with a new output directory so it reprograms the full design. [Full Cypress demo guide][cypress]

The [JTAG handoff][jtag] documents the separate USB-Blaster capture and local side-by-side PDF workflow. To rebuild and refresh that report from the accelerator checkout, with the same dataset and a connected USB-Blaster, run:

```powershell
python -m pip install Pillow numpy matplotlib
python scripts/interiors_jtag.py --rebuild
```

## Verification

- The SRAM-controller handover records zero errors in its board tests. The separate hardware SAD test application provides the synthetic-pair check. [SRAM handover](PROGRESS.md)
- The verified Cypress run returned 100 out of 100 maps byte for byte against the CPU-checked reference. It took 204.4 seconds to upload, then 123.9 seconds to compute and return the maps, at about 0.81 maps/s during that phase. [Cypress verification record][cypress]
- Run `python scripts/run_tests.py` from the accelerator checkout with Icarus Verilog (`iverilog` and `vvp`) on PATH for the self-checking RTL suite. [RTL verification guide][verification]

[controller]: https://github.com/Chippy1520/niosv-stereo-block-matching-accelerator/blob/35922ac6dcee343fabf3e58f4e7e25a704928deb/rtl/stereo_sad_accel.sv
[frontend]: https://github.com/Chippy1520/niosv-stereo-block-matching-accelerator/blob/35922ac6dcee343fabf3e58f4e7e25a704928deb/rtl/stereo_frontend.sv
[engine]: https://github.com/Chippy1520/niosv-stereo-block-matching-accelerator/blob/35922ac6dcee343fabf3e58f4e7e25a704928deb/rtl/sad_engine.sv
[backend]: https://github.com/Chippy1520/niosv-stereo-block-matching-accelerator/blob/35922ac6dcee343fabf3e58f4e7e25a704928deb/rtl/sad_search_backend.sv
[datapath]: https://github.com/Chippy1520/niosv-stereo-block-matching-accelerator/blob/35922ac6dcee343fabf3e58f4e7e25a704928deb/rtl/stereo_sad_datapath.sv
[design]: https://github.com/Chippy1520/niosv-stereo-block-matching-accelerator/blob/35922ac6dcee343fabf3e58f4e7e25a704928deb/docs/design.md
[cypress]: https://github.com/Chippy1520/niosv-stereo-block-matching-accelerator/blob/35922ac6dcee343fabf3e58f4e7e25a704928deb/docs/cypress-demo.md
[protocol]: https://github.com/Chippy1520/niosv-stereo-block-matching-accelerator/blob/35922ac6dcee343fabf3e58f4e7e25a704928deb/docs/batch-protocol.md
[jtag]: https://github.com/Chippy1520/niosv-stereo-block-matching-accelerator/blob/35922ac6dcee343fabf3e58f4e7e25a704928deb/docs/usb-handoff.md
[verification]: https://github.com/Chippy1520/niosv-stereo-block-matching-accelerator/blob/35922ac6dcee343fabf3e58f4e7e25a704928deb/docs/verification.md
