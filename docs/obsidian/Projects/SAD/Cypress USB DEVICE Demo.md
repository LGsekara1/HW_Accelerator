# Cypress USB DEVICE Demo

The DE2-115 Cypress CY7C67200 profile sends the official Interiors 100 stereo planes over USB DEVICE, preloads them into SDRAM, and returns 64-disparity VGA maps as the FPGA finishes each pair. USB-Blaster configures the FPGA. Open the run's live preview to watch maps arrive.

From the accelerator checkout, use the PowerShell launcher:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\scripts\cypress_demo.ps1 -Sof 'build/native/cypress-timing-seed2/output_files/de2_native.sof'
```

On 2026-12-09 the native USB demo returned 100 maps that matched the CPU-checked reference. All inputs uploaded in 204.4 seconds. The result phase took 123.9 seconds.

The accelerator checkout's `docs/cypress-demo.md` covers the build and Windows setup. The host writes a disparity PNG, raw map, and timing row per pair, then saves a receipt after the final ACK.

- [Stereo SAD](../../Stereo%20SAD.md)
- [SAD Verification](SAD%20Verification.md)
