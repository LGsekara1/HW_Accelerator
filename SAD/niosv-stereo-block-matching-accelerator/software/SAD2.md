# SAD2: submit an application-owned grayscale pair

[`sad2.h`](sad2.h) is a freestanding C11 interface for little-endian Nios V. Generate `sad_geometry.h` from the **same registry entry used to synthesize the accelerator**, not from the input image dimensions. For example, `python scripts/sad_profile.py sad2-vga --format c --output sad_geometry.h` then add the containing directory to the include path. Width, height, window, lanes, cores and maximum batch count are `SAD_WIDTH`, `SAD_HEIGHT`, `SAD_WINDOW`, `SAD_LANES`, `SAD_CORES`, `SAD_MAX_PAIRS`. Geometry is fixed at synthesis, not set by START. Only ID is readable from hardware.

Reserve **three** mutually disjoint allocations of `SAD2_BYTES` each. Pass absolute 4-byte-aligned byte addresses in `[0x08000000,0x10000000)` (CPU, read master and write master all share this view); do not pass offsets, general virtual pointers, or cached alias addresses. The driver checks start/end, alignment and overlap, not whether your allocator owns those addresses. Each eye and result use the same row stride, `SAD2_STRIDE = 4*ceil(width/4)`, with byte `x` of row `y` at `base + y*SAD2_STRIDE + x`, low byte first in each bus word. Copy or repack arbitrary camera/source pitches before launch. Native batch profiles require widths divisible by four. SAD2 writes a full disparity plane, **not** SAD1 cost words. Invalid border bytes are `255`; the first valid coordinate is `(SAD2_FIRST_X,SAD2_FIRST_Y)`. Ignore row-tail padding.

See [`sad2_example.c`](sad2_example.c) for caller-supplied buffers. For asynchronous use on this board:

```c
volatile uint32_t *csr = (volatile uint32_t *)(uintptr_t)SAD2_CSR;
struct sad2_buffers planes = {left_bus, right_bus, out_bus};
enum sad2_result rc = sad2_start(csr, planes);
if (rc != SAD2_OK) return rc;   /* no START written */
rc = sad2_wait(csr, poll_budget);
/* SAD2_TIMEOUT: still owns the buffers. Resume sad2_wait, don't restart. */
```

Use a single producer/owner and exclude concurrent batch firmware, interrupts, other CPUs and DMA clients from the same CSRs/planes. On the uncached board, the driver orders data/CSR operations with I/O fences. **A fence is not cache maintenance.** On a cached system use uncached mappings throughout, or dedicate complete cache lines to each plane, clean both inputs and clean/invalidate the output before START, and invalidate the output after ordered DONE before reading it. Use platform DMA synchronization for non-CPU producers. Avoid aliases and false sharing. Do not modify inputs, access output or recycle any allocation between successful START and confirmed completion. Timeouts are bounded counts of status reads, not microseconds. `sad2_run(...,0)` never submits. Busy, wrong ID, bad addresses, configuration errors and timeout are distinct results. Raw status bits are BUSY=1, DONE=2, CONFIG_ERROR=4. DONE may persist from a prior job: wait only for a job you submitted. If completion is uncertain, retain the buffers and wait again or reset the entire accelerator/memory path together; CPU reset alone is not cancellation.

## Native USB batch

### Optional depth8 mode

Every accepted BEGIN selects raw disparity. To select depth, send `SET_DEPTH8`
(kind `6`, current session, index `0`, exactly `SAD_LANES` bytes in disparity
order) once after BEGIN and before any PAIR. Wait for normal OK (`0x81`, index
`0`). Firmware validates the whole frame CRC before programming the LUT. A
depth session returns **only `0x84`** maps, with the same timing prefix and
byte count as raw `0x82`; never infer the format from pixel values or size.
Firmware streams hardware output unchanged. On any error do not fall back
to interpreting the plane as raw. INFO and the SAD1 wire protocol are unchanged.

For direct driver use, `sad2_configure(csr,lut,SAD_LANES)` clears the old LUT,
loads indexed bytes, verifies completeness, then enables it. Require success
and use `sad2_start_mode(csr,planes,1)` for every depth job. `sad2_configure(csr,0,0)`
selects raw again. Word 6 reads `0x44385531` on depth hardware; original SAD2
returns zero and supports raw only. Word 7 reports full/active, **not** table
contents or dimensions: a matched bitstream/firmware profile and exclusive
ownership remain required. Reset the accelerator before reverting to firmware
which cannot clear the LUT. A fresh CPU boot alone does not clear hardware state.

```bash
SAD_PROFILE=sad2-vga python software/batch/build.py --cypress "$CYPRESS_PCD" --output build/batch-fw/vga.elf
SAD_PROFILE=sad2-1080p python software/batch/build.py --cypress "$CYPRESS_PCD" --output build/batch-fw/1080p.elf
python software/batch/test_sad2.py
python software/batch/test_engine.py --full  # SAD1 regression
```

`build.py` uses `load_profile` (including its `SAD_PROFILES` override); other valid `sad2-*` entries select the same packed ABI. Without `SAD_PROFILE` it builds the prior controller-specific SAD1 firmware. Never pair a stale reset-RAM image with a new hardware profile.

Before every SAD2 BEGIN, send a CRC-framed SAB1 INFO (kind `5`, nonzero session, index `0`, no payload). In idle state, firmware checks the **live** ID at CSR `0x10010` and BUSY; it returns INFO_REPLY (`0x83`, same session/index), carrying seven little-endian uint32s: ID `0x53414432`, width, height, window, lanes, cores, max_pairs. All but ID come from the selected firmware geometry. The host must compare before uploading. BEGIN requires the same session. INFO during upload, compute or pending ACK fails closed. SAD1 accepts BEGIN directly and has no INFO command.

Input pairs are preloaded contiguously, followed by **two** `SAD2_BYTES` result slots after the *maximum* preload extent. MAP has the normal 16-byte timing prefix and exactly width × height bytes copied from the completed slot; no CPU disparity conversion. Frame `i+1` may start before MAP `i` is transmitted, but frame `i+2` may not reuse slot `i%2` until ACK `i`. A final ACK is required before the next handshake. Failed sessions latch; do not reuse buffers on disconnect or bad ACK. Tests cover the C driver and framed engine with memory-backed peers; they are not board timing or live USB evidence.
