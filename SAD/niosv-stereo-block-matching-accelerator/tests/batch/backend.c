/* Native test adapter only: pipe transport, aligned host RAM, synthetic CSR/timer.
 * No Nios, Avalon, USB controller, or SAD/arithmetic timing is simulated. */
#include "batch.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

static uint32_t mem[B_BYTES/4];
static unsigned launches, active, input, output, calls, stuck;
static uint32_t clock_value = UINT32_MAX - 5u;
static struct batch service;
static unsigned map_writes;

static void finish(void) {
    unsigned char *ram = (unsigned char *)mem;
    /* Never touch unwritten borders. Invalid interior and non-disparity bits
       exercise firmware masking, independent of producing real SAD values. */
    for (unsigned y=SAD_WINDOW-1; y<B_HEIGHT; ++y) for (unsigned x=SAD_WINDOW+SAD_LANES-2; x<B_WIDTH; ++x) {
        unsigned p=y*B_WIDTH+x, a=ram[input+p], b=ram[input+B_PIXELS+p];
        unsigned valid=(p % 113u != 0u);
        unsigned disparity=(a^(b>>1))%SAD_LANES;
        uint32_t cost=0x5432u & ((1u<<SAD_COST_BITS)-1);
        mem[output/4+p]=(valid ? 0x80000000u : 0u) | (disparity<<SAD_COST_BITS) | cost;
    }
    active=0;
}
static int rd(void *buf, unsigned n) {
    ++calls;
    if (fread(buf,1,n,stdin)!=n) return -1;
    return 0;
}
static int wr(const void *buf, unsigned n) {
    ++calls;
    /* The second and later jobs must actually complete during the previous
       frame's output stream. Exercise independent scratch while it is read. */
    if (active && n>=128 && !stuck) { ++map_writes; finish(); }
    if (fwrite(buf,1,n,stdout)!=n || fflush(stdout)) return -1;
    return 0;
}
static uint32_t ticks(void) { uint32_t old=clock_value; clock_value+=17; return old; }
static int start(unsigned in, unsigned out) {
    assert(!active && in==launches*B_PAIR && launches<B_MAX);
    assert(out==B_SCRATCH+(launches%2)*4*B_PIXELS);
    input=in; output=out; ++launches; active=1;
    return B_OK;
}
static uint32_t status(void) {
    if (stuck) return 1;
    if (active) finish();
    return 2;
}
int main(void) {
#ifdef _WIN32
    _setmode(_fileno(stdin), _O_BINARY); _setmode(_fileno(stdout), _O_BINARY);
#endif
    static const struct batch_io io={rd,wr,(uint8_t*)mem,50000000u,ticks,start,status};
    stuck=getenv("EMU_STUCK")!=NULL;
    memset((char*)mem+B_SCRATCH, 0xff, B_BYTES-B_SCRATCH);
    batch_init(&service,&io,1000);
    for (;;) {
        int rc=batch_step(&service);
        if(rc!=B_OK) {
            unsigned before=calls, launched=launches;
            assert(batch_step(&service)==rc && calls==before && launches==launched);
            fprintf(stderr,"latched %d starts %u overlaps %u\n",rc,launches,map_writes);
            return 0;
        }
        if(map_writes) assert(map_writes<=launches-1);
        fprintf(stderr,"step starts %u overlaps %u\n",launches,map_writes);
    }
}
