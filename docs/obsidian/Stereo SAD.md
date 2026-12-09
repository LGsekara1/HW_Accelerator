# Stereo SAD

Open `SAD/SAD.qpf` in Quartus or `SAD/SAD.qsys` in Platform Designer. The system connects the Nios V processor and stereo accelerator to external SRAM.

The [SAD project guide](../../SAD/README.md) covers the board architecture, RTL datapath, and bringup for both the SRAM project and the Cypress SDRAM demo.

- [SAD System Walkthrough](Projects/SAD/SAD%20System%20Walkthrough.md) explains the whole board design, from firmware launch through SRAM and RTL to the result map.
- [SAD Accelerator](Projects/SAD/SAD%20Accelerator.md) walks through the SystemVerilog hierarchy, controller, datapath, and Avalon handshakes.
- [SAD Firmware](Projects/SAD/SAD%20Firmware.md) covers the Nios V harness that checks hardware results against synthetic pairs with known disparities.
- [SAD External SRAM](Projects/SAD/SAD%20External%20SRAM.md) documents the Avalon-to-board interface.
- [SAD Verification](Projects/SAD/SAD%20Verification.md) points to simulation and board records.
- [Cypress USB DEVICE Demo](Projects/SAD/Cypress%20USB%20DEVICE%20Demo.md) gives the board wiring and live Interiors 100 capture entry point.
