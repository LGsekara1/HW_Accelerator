From the accelerator directory on Windows (Python 3, Quartus Programmer, USB-Blaster and Cypress DEVICE cables connected):

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\run_sad02_board.ps1
```

**Parent/build publisher contract:** publish a qualified `image.sof` and its exact `sad_profiles.json` together under each of `board-images/sad2-vga/` and `board-images/sad2-1080p/`. Ship `sha256.json` last: a UTF-8 JSON object with relative filenames as keys and full 64-hex-digit SHA256 strings as values; both files are mandatory. Default registry keys are `sad2-vga` and `sad2-1080p` respectively. Hashes detect stale/mixed files, not malicious replacement of the package; distribute only trusted, qualified builds. No build, ZIP extraction, repository registry substitution or USB simulation is performed. No manual ID entry. An old firmware lacking SAB1 INFO is not compatible. The runner checks the WinUSB service; it does not rebind or install kernel drivers.

Default outputs under `build/sad02-board-<timestamp>/` contain separate one-, three-, and (VGA only) held-ACK captures. `complete.json` means final OK received; it records the live descriptor, package/input hashes and whether an exact reference was checked. The CSV preserves device ticks and measured host delay, not an FPGA slot trace. On failure inspect the evidence and reset the board before retrying.

For one custom capture:

```powershell
.\scripts\run_sad02_board.ps1 -Mode sad2-vga -ImageDir D:\qualified\vga -ProfileName my-vga -Manifest D:\pairs\pairs.json -Reference D:\pairs\known -Output D:\runs\new
```

`-ImageDir` names the **leaf** containing the SOF. `-ProfileName` defaults to `$env:SAD_PROFILE` or the mode name; it selects a key only inside the packaged snapshot. `-Manifest` accepts the ordered rectified raw/PNG pair list and calibration described in BATCH.md. `-Reference` expects `000.disp.u8`, `001.disp.u8`, etc. Without a custom reference, frame IDs, CRC, geometry, border and disparity codes are checked, but pixel accuracy is not claimed. Built-in runs always check every byte against their host-generated known answers.
