/* The caller reserves three disjoint SDRAM planes. Not valid alongside batch firmware. */
#include "sad2.h"
enum sad2_result example_gray_pair(const uint8_t *left, const uint8_t *right,
                                   uint8_t *disparity, struct sad2_buffers planes,
                                   uint32_t polls) {
    volatile uint32_t *csr=(volatile uint32_t *)(uintptr_t)SAD2_CSR;
    if(!sad2_valid(planes)) return SAD2_ADDRESS;
    /* Caller guarantees exclusive, quiescent ownership and uncached CPU SDRAM. */
    uint8_t *l=(uint8_t *)(uintptr_t)planes.left, *r=(uint8_t *)(uintptr_t)planes.right;
    for(unsigned y=0;y<SAD_HEIGHT;y++) for(unsigned x=0;x<SAD_WIDTH;x++) {
        l[y*SAD2_STRIDE+x]=left[y*SAD_WIDTH+x];
        r[y*SAD2_STRIDE+x]=right[y*SAD_WIDTH+x];
    }
    enum sad2_result rc=sad2_run(csr,planes,polls);
    if(rc!=SAD2_OK) return rc; /* in particular: never consume a timed-out plane */
    const uint8_t *out=(const uint8_t *)(uintptr_t)planes.output;
    for(unsigned y=0;y<SAD_HEIGHT;y++) for(unsigned x=0;x<SAD_WIDTH;x++)
        disparity[y*SAD_WIDTH+x]=out[y*SAD2_STRIDE+x];
    return SAD2_OK;
}
