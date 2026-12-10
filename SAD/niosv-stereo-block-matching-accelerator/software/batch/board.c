/* Fixed uncached DE2-115 Nios V/m board profile; offsets are bytes. */
#include "batch.h"
#include <system.h>
#include "native_usb.h"
#define REG(b,o) (*(volatile uint32_t *)(uintptr_t)((b)+(o)))
_Static_assert(SAD_BASE==0x10000 && SDRAM_BASE==0x08000000, "unexpected board map");
_Static_assert(B_BYTES<=0x08000000 && B_PIXELS%4==0, "invalid SDRAM extent or plane alignment");
#ifdef SDRAM_SPAN
_Static_assert(B_BYTES<=SDRAM_SPAN,"batch does not fit SDRAM");
#endif
#ifndef ALT_CPU_MTIME_OFFSET
#define ALT_CPU_MTIME_OFFSET 0x11000u
#endif
#ifdef ALT_CPU_CPU_FREQ
_Static_assert(ALT_CPU_CPU_FREQ==50000000u,"timer clock differs from board profile");
#endif
static void fence(void) { __asm__ volatile("fence iorw,iorw" ::: "memory"); }
static uint32_t tick(void) {
    /* Intel 22.1std intel_niosv.h: NIOSV_MTIME_ADDR = timer_sw_agent + 8. */
    fence(); return REG(ALT_CPU_MTIME_OFFSET,8);
}
#ifdef SAD2_NATIVE
#include "../sad2.h"
#define CSR ((volatile uint32_t *)(uintptr_t)SAD_BASE)
static uint32_t status(void) { return sad2_status(CSR); }
static uint32_t hw_id(void) { return sad2_id(CSR); }
static int batch_result(enum sad2_result rc) {
    switch(rc) {
        case SAD2_OK: return B_OK;
        case SAD2_DEVICE: return B_DEVICE;
        case SAD2_IN_USE: return B_BUSY;
        default: return B_CONFIG;
    }
}
static int configure(const uint8_t *lut,unsigned n) {
    return batch_result(sad2_configure(CSR,lut,n));
}
static int start(unsigned in,unsigned out,int depth) {
    struct sad2_buffers b={SDRAM_BASE+in,SDRAM_BASE+in+SAD2_BYTES,SDRAM_BASE+out};
    return batch_result(sad2_start_mode(CSR,b,depth));
}
/* Identity/busy checks run during INFO so a mismatch can receive ERROR. */
int batch_board_check(void) { return B_OK; }
#else
static uint32_t status(void) { uint32_t st=REG(SAD_BASE,0); fence(); return st; }
int batch_board_check(void) {
    if(REG(SAD_BASE,16)!=0x53414431u) return B_DEVICE;
    return status()&1 ? B_BUSY : B_OK;
}
static int start(unsigned in,unsigned out) {
    int rc=batch_board_check(); if(rc) return rc;
    REG(SAD_BASE,4)=SDRAM_BASE+in; REG(SAD_BASE,8)=SDRAM_BASE+in+B_PIXELS;
    REG(SAD_BASE,12)=SDRAM_BASE+out; fence(); REG(SAD_BASE,0)=1; fence();
    return B_OK;
}
#endif
const struct batch_io batch_board={native_usb_read,native_usb_write,(uint8_t*)SDRAM_BASE,
                                   50000000u,tick,start,status
#ifdef SAD2_NATIVE
                                   ,hw_id,configure
#endif
};
