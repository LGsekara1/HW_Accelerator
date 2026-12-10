# SAD0.2 on the DE2-115

The [stereo system](../../Stereo%20SAD.md) has a selectable single-strip SAD2 packed-map controller in addition to SAD1. [Run the board test](../../../../SAD/niosv-stereo-block-matching-accelerator/docs/sad02-board.md) from the repository root with `Test-SAD02.ps1`. Configuration is volatile over USB-Blaster; inputs and outputs use Cypress USB DEVICE. The one- and three-frame cases run at VGA before HD. Save real USB maps, timestamps and an independent memory-commit trace before reporting board performance. The CPU-referenced simulations are not a physical acceptance result.

[Configuration registry](../../../../SAD/niosv-stereo-block-matching-accelerator/config/sad_profiles.json) · [Nios API](../../../../SAD/niosv-stereo-block-matching-accelerator/software/SAD2.md) · [SAD1 Cypress baseline](Cypress%20USB%20DEVICE%20Demo.md).

## Depth image

Start with the [VGA physical acceptance report and one-command test](../../../../SAD/niosv-stereo-block-matching-accelerator/docs/depth8-bench.md). The report separates software/RTL evidence from what still needs to be measured on the DE2-115.

An optional byte table between the minimum comparator and the output packer converts each winner to quantized depth before writing SDRAM. Raw disparity is still available. See [the LUT, scale and invalid-pixel contract](../../../../SAD/niosv-stereo-block-matching-accelerator/docs/depth8.md). Earlier SAD1 board runs did not exercise this mode.
