# Change SAD1 board parameters

Edit **[sad_profiles.json](sad_profiles.json)**. For the lab DE2-115 edit the `cypress` entry; `isp1362` is the other native USB board revision. `parent-sram` is consumed by the separate SRAM bring-up application in the HW_Accelerator parent project. These entries are independent. They do not configure the JTAG mailbox, benchmark sweeps, or an experimental SAD2 board.

| Field | What changes |
| --- | --- |
| `width`, `height` | Pixels per eye. Supply rectified grayscale planes at exactly this resolution; no resizing happens. If images are resampled, use calibration for the new resolution. |
| `cores` | Number of FPGA strip processors (`N`); each handles a band of output rows. Not the number of Nios CPUs. |
| `window` | Side of the square SAD window (`K`); also changes the cost-field width and valid border. |
| `lanes` | Number of candidate disparities **per core**; 64 means disparities 0–63. Not the strip count. |
| `max_pairs` | Native input pairs reserved in SDRAM. This is capacity, not the number of STARTs issued simultaneously. The SRAM test uses one pair. |

From this repository, preview the settings and generate the native system (Windows Git Bash):

```sh
python scripts/sad_profile.py cypress
NATIVE_USB_CONTROLLER=cypress bash hardware/de2_native/build.sh --generate
```

`--generate` elaborates the hardware and checks the actual `.sopcinfo`; it neither produces a fitted bitstream nor programs anything. Use the [native build instructions](../hardware/de2_native/README.md) for a matched FPGA image and Nios firmware. The build directory retains `sad_profiles.json`; the Tcl generator, map checker and firmware builder consume this snapshot. The Cypress PowerShell demo uses that snapshot automatically for an image in its build directory. When running the Python client directly, set `SAD_PROFILES` to the **absolute snapshot path** and use `--cypress` (omit for `isp1362`). SAB1 cannot discover the flashed geometry. A valid config is not a timing or fit guarantee.

For the parent SRAM design run `python scripts/sync_sad_profile.py` **from the parent repo**, regenerate Platform Designer synthesis files, then rebuild the FPGA and Nios app. Do not hand-edit generated headers, the `.qsys` parameters, or generated RTL. Changing the JSON alone does not change a loaded FPGA.

The validator checks word-aligned width, nonempty search area, rows per core, supported integer ranges, and memory capacity. Native SAD1 reserves `(2 × max_pairs + 8) × width × height` bytes (two raw result slots). The SRAM app reserves `7 × width × height`. Use `python -m unittest discover -s tests/profile -v` to exercise a non-VGA profile across Tcl, C and the native host. Native builds generate the C header directly from the snapshot; there is no checked-in native header to maintain. Legacy byte-for-byte protocol regressions use a frozen **test fixture**, not your board settings.
