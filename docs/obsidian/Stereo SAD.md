# Stereo SAD

On branch `sad0.2`, start with [SAD0.2 Windows and Nios](Projects/SAD/SAD0.2.md). The original SRAM project and the prior SAD1 demo remain separate.

Open `SAD/SAD.qpf` in Quartus or `SAD/SAD.qsys` in Platform Designer. The system connects the Nios V processor and stereo accelerator to external SRAM.

The [SAD project guide](../../SAD/README.md) covers the board architecture, RTL datapath, and bringup for both the SRAM project and the Cypress SDRAM demo.

**Change the configuration:** edit [sad_profiles.json](../../SAD/niosv-stereo-block-matching-accelerator/config/sad_profiles.json), not RTL defaults or generated headers. Select `cypress` for the USB DEVICE demo or `parent-sram` for the local SRAM project. `cores` splits the image into parallel strips; `lanes` is the number of disparity candidates inside each strip. See [build and verification steps](../../SAD/niosv-stereo-block-matching-accelerator/config/README.md).

- [SAD System Walkthrough](Projects/SAD/SAD%20System%20Walkthrough.md) explains the whole board design, from firmware launch through SRAM and RTL to the result map.
- [SAD Accelerator](Projects/SAD/SAD%20Accelerator.md) walks through the SystemVerilog hierarchy, controller, datapath, and Avalon handshakes.
- [SAD Firmware](Projects/SAD/SAD%20Firmware.md) covers the Nios V harness that checks hardware results against synthetic pairs with known disparities.
- [SAD External SRAM](Projects/SAD/SAD%20External%20SRAM.md) documents the Avalon-to-board interface.
- [SAD Verification](Projects/SAD/SAD%20Verification.md) points to simulation and board records.
- [Cypress USB DEVICE Demo](Projects/SAD/Cypress%20USB%20DEVICE%20Demo.md) gives the board wiring and live Interiors 100 capture entry point.
