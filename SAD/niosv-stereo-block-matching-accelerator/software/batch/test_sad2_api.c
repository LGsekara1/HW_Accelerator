#include <assert.h>
#include <stdint.h>
static unsigned fences;
#define SAD2_FENCE() (++fences)
#include "../sad2.h"
int main(void) {
    /* Test-only geometry with tail padding: 13 pixels take 4 whole words. */
    _Static_assert(SAD2_STRIDE==16 && SAD2_BYTES==80 && SAD2_FIRST_X==6 && SAD2_FIRST_Y==2,"geometry");
    volatile uint32_t csr[5]={0,0,0,0,0x53414431};
    struct sad2_buffers b={SAD2_RAM,SAD2_RAM+80,SAD2_RAM_END-80};
    assert(sad2_valid(b)); assert(sad2_start(csr,b)==SAD2_DEVICE);
    csr[4]=SAD2_HW_ID; csr[0]=SAD2_BUSY;
    assert(sad2_start(csr,b)==SAD2_IN_USE && csr[1]==0);
    assert(!sad2_plane_valid(SAD2_RAM-4) && !sad2_plane_valid(UINT32_MAX-3));
    assert(!sad2_plane_valid(SAD2_RAM_END-76) && !sad2_plane_valid(SAD2_RAM+1));
    struct sad2_buffers bad=b;
    bad.right=b.left+76; assert(!sad2_valid(bad));
    bad=b; bad.output=b.left; assert(!sad2_valid(bad));
    bad.output=b.right+4; assert(!sad2_valid(bad));
    assert(sad2_start(csr,bad)==SAD2_ADDRESS);
    csr[0]=0; assert(sad2_run(csr,b,0)==SAD2_TIMEOUT && !csr[0]);
    assert(sad2_run(csr,b,2)==SAD2_TIMEOUT && csr[0]==1);
    assert(csr[1]==b.left && csr[2]==b.right && csr[3]==b.output);
    csr[0]=3; unsigned f=fences; assert(sad2_wait(csr,3)==SAD2_TIMEOUT && fences-f==3);
    csr[0]=6; assert(sad2_wait(csr,1)==SAD2_CONFIG);
    csr[0]=2; assert(sad2_wait(csr,1)==SAD2_OK);
}
