# SAD0.2: Windows board run

**Target:** DE2-115 with the Cypress CY7C67200 USB DEVICE connector. `sad0.2` is the integration branch; the IP identifies itself as SAD2 (`0x53414432`). The earlier SAD1 board, firmware and JTAG projects remain separate. The 100-pair board results in older notes are SAD1 results, not results for this branch.

## On the bench

**Testing depth8 on hardware?** Start with the [tested revision, two-frame VGA oracle and evidence to return](depth8-bench.md). This is separate from the earlier fit and historical results below.

**Build evidence:** the full offline RTL run passed 169 cases. On the integration host the 1080p design fitted the EP4CE115F29C7 at the configured 50 MHz; worst constrained setup/hold slacks were +0.194/+0.165 ns. Quartus then reported **115003** (Nios V/m IP not licensed on this host) and wrote **no SOF**, despite printing “Assembler was successful.” This is not a board pass. Use a Quartus installation licensed for Nios V/m, not only for Questa simulation. No commercial firmware or prebuilt SOF is published here.

From the **outer repository root**, connect USB-Blaster for volatile configuration and the **separate USB DEVICE cable for all image data**, then run in Windows PowerShell:

```powershell
powershell -ExecutionPolicy Bypass -File .\Test-SAD02.ps1
```

On a clean checkout the launcher prepares both images **before programming**: it locates Quartus Lite 22.1std, obtains the hash-checked USB DEVICE header directly from the official Terasic CD, cross-builds the Nios firmware and fits each FPGA image. Allow time for this first run. Subsequent unchanged runs reuse the locally checked bundles in `build/sad02-images`. It is not a browser download of an unqualified SOF. The first build requires Git for Windows, Python 3, Quartus with Cyclone IV E and the Nios V/m IP entitlement, an RV32-capable GCC (`RVCC` if not discoverable), and the lab's WinUSB binding. For an offline lab set `CYPRESS_PCD` to the official v3.0.6 header. Use `-PrepareOnly` to complete setup without touching hardware. A trusted lab that already has qualified bundles can use `-Images D:\lab-images` with one subdirectory per profile (`image.sof`, exact profile snapshot and SHA-256 manifest); this skips the compiler and fit. Do not redistribute proprietary vendor materials without permission.

The host checks the cable/FPGA, bulk endpoints, live hardware ID and firmware geometry *before* uploading inputs. It runs VGA one pair, three pairs, then three with ACK(0) held back; next it runs HD one pair and three pairs. Each returned map is checked byte-for-byte and saved with IDs and timings. An error stops the run: do not reuse its output directory or issue a second START into an active job. Attach the `complete.json` / telemetry or failure logs to the bench report. Record a hardware trace for physical completion, under contention, and no slot overwrite before ACK. USB round trip and Nios-observed ticks are not the physical commit interval. This board integration uses the existing closed-page SDRAM controller; packed SAD2 output reduces traffic but the controller still performs single-word physical transfers. Measure against SAD1 on identical inputs before claiming a speedup.

## Change one setup; use your own workload

For a **depth image**, add integer `width` and `height` and your rectified camera calibration to the manifest, then run this from the outer root:

```powershell
.\Test-SAD02.ps1 -Profile sad2-vga -Depth8 -Manifest D:\stereo\pairs.json -MetresPerCode 0.10
```

This requires the updated FPGA **and** firmware. It writes an 8-bit PGM for each pair; do not pass raw disparity references to this command. See [what each byte means](depth8.md) and [required manifest fields](../host/windows/DEPTH8.md). Without `-Depth8`, the existing raw-disparity suite is unchanged. Prior fit and board results above are not depth-mode measurements.

Edit only [config/sad_profiles.json](../config/sad_profiles.json) for width, height, window, lanes and batch capacity. Edit `sad2-vga` or `sad2-1080p`, or add your own `sad2-*` key. SAD2 has **one** strip (`cores: 1`); `lanes` is the number of disparity candidates. Compile-time dimensions are not runtime START arguments. The build, C header and Windows host consume the same snapshot. Word-aligned width, a nonempty valid crop and `(2*max_pairs+2)*width*height <= 128 MiB` are required. The two packed HD output buffers alone take 4,147,200 bytes and belong in SDRAM, not 2 MiB SRAM.

```powershell
.\Test-SAD02.ps1 -Profile sad2-1080p -Manifest D:\stereo\pairs.json -Reference D:\stereo\expected
```

Use the [manifest format](../host/windows/BATCH.md) (rectified grayscale raw or PNG). Reference maps are optional for custom data; without them a successful transfer is not a pixel-accuracy check. To submit jobs from a Nios application use the [C API](../software/SAD2.md), [header](../software/sad2.h) and [working call pattern](../software/sad2_example.c). Either start asynchronously and poll, or submit and wait with a bounded timeout. Output is **one byte per pixel**, `0xff` invalid, not the SAD1 cost record. Pass three aligned, disjoint absolute SDRAM regions within the configured geometry. One START processes one pair; firmware schedules batches. See the [burst controller walkthrough](modules/stereo_sad_burst.md) and [hardware integration](../hardware/de2_native/README.md).
