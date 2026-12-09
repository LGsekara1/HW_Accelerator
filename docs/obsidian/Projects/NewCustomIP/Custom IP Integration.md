# Custom IP Integration

`NewCustomIP/NewCustomIP.qsys` maps the Avalon slave of `customIP_0` into the Nios V address space. `NewCustomIP/customIP_hw.tcl` registers the component and selects the top module described in [Matrix Accelerator RTL](Matrix%20Accelerator%20RTL.md).

The generated peripheral definitions are in `NewCustomIP/software/bsp/system.h`.
