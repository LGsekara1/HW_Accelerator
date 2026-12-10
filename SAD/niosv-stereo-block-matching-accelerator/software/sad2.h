/* SAD2 native, little-endian Nios V interface. Include a generated geometry header. */
#ifndef NIOS_SAD2_H
#define NIOS_SAD2_H
#include <stdint.h>
#ifndef SAD_WIDTH
#include "sad_geometry.h"
#endif
#define SAD2_HW_ID UINT32_C(0x53414432)
#define SAD2_CSR UINT32_C(0x10000)
#define SAD2_RAM UINT32_C(0x08000000)
#define SAD2_RAM_END UINT32_C(0x10000000) /* exclusive */
enum { SAD2_STRIDE=(SAD_WIDTH+3)/4*4, SAD2_BYTES=SAD2_STRIDE*SAD_HEIGHT,
       SAD2_FIRST_X=SAD_WINDOW+SAD_LANES-2, SAD2_FIRST_Y=SAD_WINDOW-1,
       SAD2_INVALID=255, SAD2_BUSY=1, SAD2_DONE=2, SAD2_CONFIG_ERROR=4 };
_Static_assert(SAD2_BYTES>0 && SAD2_BYTES<=SAD2_RAM_END-SAD2_RAM,"invalid SAD2 geometry");
enum sad2_result { SAD2_OK, SAD2_ADDRESS, SAD2_DEVICE, SAD2_IN_USE, SAD2_CONFIG, SAD2_TIMEOUT };
/* Three absolute byte bases, each for one SAD2_BYTES allocation. */
struct sad2_buffers { uint32_t left, right, output; };
#ifndef SAD2_FENCE
#define SAD2_FENCE() __asm__ volatile("fence iorw,iorw" ::: "memory")
#endif
static inline int sad2_plane_valid(uint32_t a) {
    return !(a & 3u) && a>=SAD2_RAM && a<=SAD2_RAM_END-SAD2_BYTES;
}
static inline int sad2_separate(uint32_t a,uint32_t b) {
    return (a>b ? a-b : b-a)>=SAD2_BYTES;
}
static inline int sad2_valid(struct sad2_buffers b) {
    return sad2_plane_valid(b.left) && sad2_plane_valid(b.right) && sad2_plane_valid(b.output) &&
           sad2_separate(b.left,b.right) && sad2_separate(b.left,b.output) && sad2_separate(b.right,b.output);
}
/* csr points to an uncached, word-aligned CSR mapping. Only one software owner. */
static inline uint32_t sad2_id(volatile uint32_t *csr) { return csr[4]; }
static inline uint32_t sad2_status(volatile uint32_t *csr) {
    uint32_t st=csr[0]; SAD2_FENCE(); return st;
}
#define SAD2_DEPTH_CAP UINT32_C(0x44385531)
#ifndef SAD2_DEPTH_READ
#define SAD2_DEPTH_READ(c,i) ((c)[i])
#define SAD2_DEPTH_WRITE(c,i,v) ((c)[i]=(v))
#endif
static inline enum sad2_result sad2_idle(volatile uint32_t *csr) {
    if(sad2_id(csr)!=SAD2_HW_ID) return SAD2_DEVICE;
    if(sad2_status(csr)&SAD2_BUSY) return SAD2_IN_USE;
    return SAD2_OK;
}
/* NULL/0 selects raw. Only the original (zero capability) device is
 * accepted without mode readback; never write extension CSRs on it. */
static inline enum sad2_result sad2_configure(volatile uint32_t *csr,const uint8_t *lut,unsigned n) {
    if(n!=(lut ? SAD_LANES : 0u)) return SAD2_CONFIG;
    enum sad2_result rc=sad2_idle(csr); if(rc) return rc;
    uint32_t cap=SAD2_DEPTH_READ(csr,6);
    if(cap!=SAD2_DEPTH_CAP) return !cap && !lut ? SAD2_OK : SAD2_DEVICE;
    SAD2_DEPTH_WRITE(csr,6,0); SAD2_FENCE();
    if(SAD2_DEPTH_READ(csr,7)!=0) return SAD2_CONFIG;
    if(!lut) return SAD2_OK;
    for(unsigned i=0;i<n;i++) SAD2_DEPTH_WRITE(csr,7,(i<<8)|lut[i]);
    SAD2_FENCE();
    if(SAD2_DEPTH_READ(csr,7)!=2) return SAD2_CONFIG;
    SAD2_DEPTH_WRITE(csr,6,1); SAD2_FENCE();
    return SAD2_DEPTH_READ(csr,7)==3 ? SAD2_OK : SAD2_CONFIG;
}
static inline enum sad2_result sad2_start_mode(volatile uint32_t *csr,struct sad2_buffers b,int depth) {
    if(!sad2_valid(b)) return SAD2_ADDRESS;
    enum sad2_result rc=sad2_idle(csr); if(rc) return rc;
    uint32_t cap=SAD2_DEPTH_READ(csr,6);
    if(cap==SAD2_DEPTH_CAP) {
        if(SAD2_DEPTH_READ(csr,7)!=(depth ? 3u : 0u)) return SAD2_CONFIG;
    } else if(cap || depth) return SAD2_DEVICE;
    csr[1]=b.left; csr[2]=b.right; csr[3]=b.output;
    SAD2_FENCE(); csr[0]=1; SAD2_FENCE(); return SAD2_OK;
}
static inline enum sad2_result sad2_start(volatile uint32_t *csr,struct sad2_buffers b) {
    return sad2_start_mode(csr,b,0);
}
/* Only wait for a job you submitted. A poll timeout does not cancel the job. */
static inline enum sad2_result sad2_wait(volatile uint32_t *csr, uint32_t polls) {
    while(polls--) {
        uint32_t st=sad2_status(csr);
        if(st&SAD2_CONFIG_ERROR) return SAD2_CONFIG;
        if((st&(SAD2_BUSY|SAD2_DONE))==SAD2_DONE) return SAD2_OK;
    }
    return SAD2_TIMEOUT;
}
static inline enum sad2_result sad2_run(volatile uint32_t *csr, struct sad2_buffers b,uint32_t polls) {
    if(!polls) return sad2_valid(b) ? SAD2_TIMEOUT : SAD2_ADDRESS;
    enum sad2_result rc=sad2_start(csr,b);
    return rc==SAD2_OK ? sad2_wait(csr,polls) : rc;
}
#endif
