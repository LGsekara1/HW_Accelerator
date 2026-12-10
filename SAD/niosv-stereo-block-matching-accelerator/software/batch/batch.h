#ifndef SAD_BATCH_H
#define SAD_BATCH_H
#include <stdint.h>
#ifndef SAD_WIDTH
#include "sad_geometry.h" /* generated for this build by scripts/sad_profile.py */
#endif
enum { B_WIDTH=SAD_WIDTH, B_HEIGHT=SAD_HEIGHT, B_PIXELS=B_WIDTH*B_HEIGHT,
       B_PAIR=2*B_PIXELS, B_MAX=SAD_MAX_PAIRS, B_SCRATCH=B_MAX*B_PAIR,
#ifdef SAD2_NATIVE
       B_SLOT=B_PIXELS,
#else
       B_SLOT=4*B_PIXELS,
#endif
       B_BYTES=B_SCRATCH+2*B_SLOT, B_CHUNK=512 };
enum batch_error { B_OK, B_HEADER, B_SESSION, B_ORDER, B_CRC, B_IO,
                   B_DEVICE, B_BUSY, B_CONFIG, B_TIMEOUT };
struct batch_io {
    /* Exact transfers; return zero or requested byte count; negative = lost link. */
    int (*read)(void *, unsigned);
    int (*write)(const void *, unsigned);
    uint8_t *ram; /* aligned, uncached B_BYTES; physical base is adapter private */
    uint32_t hz;
    uint32_t (*tick)(void);
#ifdef SAD2_NATIVE
    int (*start)(unsigned input_offset, unsigned output_offset, int depth);
#else
    int (*start)(unsigned input_offset, unsigned output_offset);
#endif
    uint32_t (*status)(void); /* ordered SAD control/status read */
#ifdef SAD2_NATIVE
    uint32_t (*id)(void); /* live hardware ID, not firmware geometry */
    int (*configure)(const uint8_t *lut,unsigned n); /* NULL/0 = raw */
#endif
};
struct batch {
    const struct batch_io *io;
    uint32_t session, count, loaded, sent, start_tick, poll_budget;
    unsigned running, awaiting_ack, failed;
    uint32_t done_tick;
#ifdef SAD2_NATIVE
    uint32_t info_session;
    unsigned depth;
#endif
    uint8_t buf[B_CHUNK];
};
/* Single owner. Initialize only after accelerator and stream are quiescent.
 * step consumes one whole command, returning B_OK or a latched batch_error. */
void batch_init(struct batch *, const struct batch_io *, uint32_t poll_budget);
int batch_step(struct batch *);
extern const struct batch_io batch_board;
int batch_board_check(void);
#endif
