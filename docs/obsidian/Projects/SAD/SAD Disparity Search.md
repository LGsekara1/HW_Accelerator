# SAD Disparity Search

Start with `sad_search_backend.sv` in the nested checkout's `rtl/` directory. `sad_engine.sv` computes the rolling window cost for one disparity, and `comparator_tree.sv` selects the lowest cost, breaking a tie in favor of the smaller disparity. The [accelerator walkthrough](SAD%20Accelerator.md) explains lane generation and coordinate timing. [SAD Firmware](SAD%20Firmware.md) checks hardware results against the known disparity of each synthetic pair.
