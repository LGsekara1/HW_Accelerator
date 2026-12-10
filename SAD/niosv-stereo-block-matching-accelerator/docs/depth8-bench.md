# Lakindu: first physical SAD2 depth test

**Decision: start with VGA image preparation. Program only the exact locally qualified image.** The RTL, firmware, Windows client and test oracle have passed offline checks. Nobody has reported a physical SAD2 depth capture for this revision. No programming image is distributed with this report; old SAD1 images and pre-depth SAD2 fit results are not substitutes.

## Run from Windows PowerShell

Use a clean checkout so a previous bitstream or modified profile cannot be mistaken for this revision:

```powershell
git clone --branch sad0.2 --single-branch https://github.com/LGsekara1/HW_Accelerator.git HW-SAD2-bench
cd HW-SAD2-bench
git rev-parse HEAD
powershell -NoProfile -ExecutionPolicy Bypass -File .\Test-SAD02Depth.ps1 -PrepareOnly
```

`-PrepareOnly` generates two synthetic VGA pairs and qualifies the VGA image **without touching the board**. Use Windows Python 3.10+, Git for Windows, Quartus 22.1std with Cyclone IV E and **Nios V/m IP entitlement**, RV32 GCC (`RVCC` if not on PATH), and the official Terasic v3.0.6 Cypress header (downloaded by the preparer or supplied via `CYPRESS_PCD`). See [first-run setup](sad02-board.md). If the assembler says **115003**, any constrained slack is negative, the reset image mismatches, or no SOF exists: **stop**. Keep the logs and build on a licensed machine; do not override the gate with an old SOF. The default path uses a source-fingerprinted cache and verifies hashes.

Connect the DE2-115's **USB-Blaster for volatile configuration** and the separate **Cypress USB DEVICE for data** (WinUSB, `09FB:0DE2`, bulk OUT `02` / IN `81`). Then run the one-command acceptance test in the same checkout:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\Test-SAD02Depth.ps1
```

No camera, external dataset or calibration file is needed. The command generates fresh inputs, programs the qualified VGA image, loads the test LUT, captures two PGMs and independently checks every pixel. It prints `PASS: physical VGA depth acceptance` **only after** the checker succeeds. Each invocation uses a fresh output directory. Keep `console.txt` even on failure; do not retry inside a partial run.

| VGA frame | Known disparity | Expected valid depth byte | Invalid pixels |
|---|---:|---:|---|
| `000.depth.u8.pgm` | 1 | 126 | 255 |
| `001.depth.u8.pgm` | 63 | 2 | 255 |

Test-only calibration: focal length 126 px, baseline 0.1 m, principal-point offset 0, scale 0.10 m/code. For each 640×480 frame, the first 10 rows and first 73 columns of the remaining rows are invalid (40,710 pixels). All 266,490 pixels in the remaining 567×470 crop must equal the expected byte. PGM headers, frame order, session, LUT and completion record are also checked. This verifies the byte path, **not real-world camera accuracy**.

## Evidence already available

Tested implementation: [board `f9cdc0e`](https://github.com/LGsekara1/HW_Accelerator/commit/f9cdc0eea8eaa986c5d9f4f262315ca8eb862bee) and [standalone `c031d52`](https://github.com/Chippy1520/niosv-stereo-block-matching-accelerator/commit/c031d525b17fff3f277cb2895aa30bc860b2b30c). The bench scripts and this report do not change the FPGA, firmware, calibration algorithm or wire protocol.

| Gate | Observed result |
|---|---|
| [Standalone RTL CI](https://github.com/Chippy1520/niosv-stereo-block-matching-accelerator/actions/runs/48615832854) | 169 simulation cases passed; full-frame and strip jobs passed. Depth-specific benches passed at 1, 5, 32 and 64 lanes. |
| 64-lane Quartus accelerator **only** | K=11, VGA, `stereo_sad_burst`: Analysis & Synthesis passed; 60,612 estimated LEs, 31,533 registers, 133,120 memory bits, 24 M9K RAM nodes, 0 errors / 3 warnings. [Scope, warnings and reproduction command](https://github.com/Chippy1520/niosv-stereo-block-matching-accelerator/blob/sad2-overlap-bursts/docs/depth8-verification.md). Not board timing. |
| [Integrated SAD2 CI](https://github.com/LGsekara1/HW_Accelerator/actions/runs/48615861955) | Firmware API, CRC/session/ACK and geometry tests passed, including the legacy 100-map raw regression with 99 overlaps. These are modeled transfers. |
| Windows depth host ↔ compiled C batch firmware | Ad-hoc byte-pipe runs passed for three VGA and three 1080p maps: **921,600** and **6,220,800** pixels checked. USB, timestamps and accelerator results were modeled, not measured on a board. |
| RV32 firmware and reset RAM | Cross-built both profiles; ELF load bytes matched the generated RAM image (VGA **5,870**, HD **5,934**). Links warned of an RWX LOAD segment. This checks reset contents, not CPU execution on silicon. |
| Known-answer bench | Generated deterministic inputs and checked P5 output from the real host writer with modeled replies. Deliberately corrupted header, length, margins, crop and LUT were rejected. |
| Physical connection on integration host | `jtagconfig`: no hardware; Windows libusb backend loaded and enumerated **0** matching Cypress devices. No physical programming, USB throughput, depth accuracy or board latency claimed. |

**Full-board build status at handoff:** fresh `sad2-vga` and `sad2-1080p` preparation runs for `f9cdc0e` generated the Nios systems and embedded firmware, then entered Quartus mapping. Neither had produced a qualified SOF at this checkpoint. The physical handoff issue tracks their final fitter, timing and assembler outcomes. This is distinct from the successful standalone accelerator synthesis above.

## What to send back

Reply on the repository handoff issue with **PASS / BLOCKED / FAIL**, tested Git SHA, board revision, profile and Quartus version. Include the bundle `build.json`/`sha256.json` (not the vendor header or SOF); setup and hold slacks; `console.txt`; and, for a capture, `metadata.json`, `complete.json`, both PGMs or their SHA-256 hashes, and the checker verdict. Redact local paths/device serials as needed. A missing `complete.json`, a missing independent checker pass or a zero-error assembler log with no qualified SOF is not a pass.

After VGA passes, run `Test-SAD02.ps1 -Profile sad2-vga` for raw one/three/held-ACK regression. Qualify HD separately with `Test-SAD02.ps1 -Profile sad2-1080p -PrepareOnly`; for HD depth use `Test-SAD02.ps1 -Profile sad2-1080p -Depth8 -Manifest <HD-pairs.json>` with a **1920×1080** manifest. Do not reuse the VGA fixture as HD calibration. Use rectified images and measured calibration for real camera data; see [the manifest contract](../host/windows/DEPTH8.md). Capture a hardware trace for physical write completion and slot ownership before claiming latency or throughput.
