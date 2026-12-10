/* In-memory SAB1 peer with synthetic packed-map producer; no FPGA timing model. */
#include "batch.h"
#include <assert.h>
#include <string.h>
static uint32_t arena[B_BYTES/4];
static uint8_t *const ram=(uint8_t *)arena;
static unsigned starts, status_value, tick_count;
static uint32_t device;
static uint8_t input[B_PAIR+28], reply[B_PIXELS+64];
static unsigned ip,op,ilen;
static int rd(void *p,unsigned n) { assert(ip+n<=ilen); memcpy(p,input+ip,n); ip+=n; return n; }
static int wr(const void *p,unsigned n) { assert(op+n<=sizeof reply); memcpy(reply+op,p,n); op+=n; return n; }
static uint32_t tick(void) { return tick_count++; }
static uint32_t id(void) { return device; }
static uint32_t status(void) { return status_value; }
static unsigned config_calls,depth_active,config_error;
static uint8_t lut[SAD_LANES];
static int configure(const uint8_t *table,unsigned n) {
    config_calls++;
    if(config_error) return config_error;
    if(table) { assert(n==sizeof lut); memcpy(lut,table,n); } else assert(!n);
    depth_active=table!=0;
    return B_OK;
}
static int start(unsigned in,unsigned out,int depth) {
    if((unsigned)depth!=depth_active) return B_CONFIG;
    assert(in==starts*B_PAIR && out==B_SCRATCH+(starts%2)*B_PIXELS);
    for(unsigned i=0;i<B_PIXELS;i++) {
        uint8_t d=ram[in+i]^ram[in+B_PIXELS+i];
        ram[out+i]=depth ? lut[d%SAD_LANES] : d;
    }
    starts++; return B_OK;
}
static const struct batch_io io={rd,wr,(uint8_t *)arena,50000000,tick,start,status,id,configure};
static uint32_t crc(const uint8_t *p,unsigned n) {
    uint32_t c=~0u; while(n--) { c^=*p++; for(int j=0;j<8;j++) c=(c>>1)^((c&1)?0xedb88320u:0u); } return ~c;
}
static void put(uint8_t *p,uint32_t v) { for(int i=0;i<4;i++,v>>=8) p[i]=(uint8_t)v; }
static uint32_t get(const uint8_t *p) { uint32_t n=0; for(int i=3;i>=0;i--) n=n*256+p[i]; return n; }
static struct batch s;
static void init(void) { batch_init(&s,&io,2); starts=config_calls=config_error=0; depth_active=1; device=0x53414432; status_value=2; }
static void command(unsigned kind,unsigned sid,unsigned ix,unsigned n,int corrupt,unsigned err,unsigned response) {
    ip=op=0; ilen=n+28;
    put(input,0x31424153); put(input+4,1); put(input+8,kind); put(input+12,sid); put(input+16,ix); put(input+20,n);
    for(unsigned i=0;i<n;i++) input[24+i]=(i<B_PIXELS ? i+ix : (i-B_PIXELS)*7+2*ix);
    if(kind==6) for(unsigned i=0;i<n;i++) input[24+i]=(uint8_t)(255-17*i);
    put(input+24+n,crc(input,24+n)^corrupt);
    assert(batch_step(&s)==(int)err && get(reply)==0x31424153 && get(reply+4)==1);
    assert(get(reply+8)==response && get(reply+12)==sid);
    assert(get(reply+20)+28==op && crc(reply,op-4)==get(reply+op-4));
    if(err==B_TIMEOUT) assert(get(reply+16)==0); /* RUN timeout reports failing frame */
    else if(kind==4 && err==B_CONFIG) assert(get(reply+16)==ix+1); /* map being prepared */
    else if(response!=0x82 && response!=0x84) assert(get(reply+16)==ix);
    if(err) { assert(op==32 && get(reply+24)==err); assert(batch_step(&s)==(int)err); }
}
static void info(unsigned sid) {
    command(5,sid,0,0,0,0,0x83); const unsigned expected[]={0x53414432,SAD_WIDTH,SAD_HEIGHT,SAD_WINDOW,SAD_LANES,SAD_CORES,B_MAX};
    assert(op==56); for(unsigned i=0;i<7;i++) assert(get(reply+24+4*i)==expected[i]);
}
static void preload(void) {
    init(); info(11); command(1,11,3,0,0,0,0x81);
    for(unsigned i=0;i<3;i++) command(2,11,i,B_PAIR,0,0,0x81);
}
static void check_map(unsigned ix) {
    assert(op==B_PIXELS+44 && get(reply+16)==ix && get(reply+36)==ix);
    for(unsigned i=0;i<B_PIXELS;i++) assert(reply[40+i]==(uint8_t)((i+ix)^(i*7+2*ix)));
}
static void begin(void) { init(); info(11); command(1,11,2,0,0,0,0x81); assert(config_calls==1 && !depth_active); }
static void depth_tests(void) {
    init(); info(11); command(6,11,0,SAD_LANES,0,B_SESSION,255); assert(!config_calls);
    begin(); command(6,12,0,SAD_LANES,0,B_SESSION,255); assert(config_calls==1);
    begin(); command(6,11,1,SAD_LANES,0,B_ORDER,255); assert(config_calls==1);
    begin(); command(6,11,0,SAD_LANES-1,0,B_HEADER,255); assert(config_calls==1);
    begin(); command(6,11,0,SAD_LANES+1,0,B_HEADER,255); assert(config_calls==1);
    begin(); command(6,11,0,SAD_LANES,1,B_CRC,255); assert(config_calls==1 && !starts);
    begin(); config_error=B_DEVICE; command(6,11,0,SAD_LANES,0,B_DEVICE,255); assert(!s.depth);
    begin(); command(2,11,0,B_PAIR,0,0,0x81); command(6,11,0,SAD_LANES,0,B_ORDER,255); assert(config_calls==1);
    begin(); command(6,11,0,SAD_LANES,0,0,0x81); command(6,11,0,SAD_LANES,0,B_ORDER,255); assert(config_calls==2);
    begin(); command(6,11,0,SAD_LANES,0,0,0x81);
    for(unsigned i=0;i<2;i++) command(2,11,i,B_PAIR,0,0,0x81);
    for(unsigned i=0;i<2;i++) {
        command(i?4:3,11,i?0:2,0,0,0,0x84);
        assert(op==B_PIXELS+44 && get(reply+16)==i && get(reply+36)==i);
        for(unsigned j=0;j<B_PIXELS;j++) {
            uint8_t d=(uint8_t)((j+i)^(j*7+2*i));
            assert(reply[40+j]==(uint8_t)(255-17*(d%SAD_LANES)));
        }
    }
    command(4,11,1,0,0,0,0x81); info(22); command(1,22,1,0,0,0,0x81);
    assert(!depth_active); starts=0; command(2,22,0,B_PAIR,0,0,0x81); command(3,22,1,0,0,0,0x82); check_map(0);
    begin(); for(unsigned i=0;i<2;i++) command(2,11,i,B_PAIR,0,0,0x81);
    depth_active=1; command(3,11,2,0,0,B_CONFIG,255); assert(!starts && get(reply+16)==2); /* start rejection echoes RUN index */
    init(); info(11); command(1,11,3,0,0,0,0x81); command(6,11,0,SAD_LANES,0,0,0x81);
    for(unsigned i=0;i<3;i++) command(2,11,i,B_PAIR,0,0,0x81);
    command(3,11,3,0,0,0,0x84); assert(starts==2);
    depth_active=0; /* mode lost before pipelined third launch: no more maps */
    command(4,11,0,0,0,B_CONFIG,255); assert(starts==2);
}
int main(void) {
    depth_tests();
    init(); command(1,11,1,0,0,B_SESSION,255);
    init(); info(11); command(1,12,1,0,0,B_SESSION,255);
    init(); command(5,11,1,0,0,B_ORDER,255);
    init(); command(5,11,0,1,0,B_HEADER,255);
    init(); command(5,11,0,0,1,B_CRC,255);
    init(); device--; command(5,11,0,0,0,B_DEVICE,255);
    init(); status_value=1; command(5,11,0,0,0,B_BUSY,255);
    preload(); command(5,11,0,0,0,B_ORDER,255);
    preload(); status_value=1; command(3,11,3,0,0,B_TIMEOUT,255); assert(starts==1);
    preload(); command(3,11,3,0,0,0,0x82); command(4,11,1,0,0,B_ORDER,255); assert(starts==2);
    preload(); command(3,11,3,0,0,0,0x82); check_map(0); assert(starts==2);
    command(4,11,0,0,0,0,0x82); check_map(1); assert(starts==3);
    command(4,11,1,0,0,0,0x82); check_map(2);
    command(4,11,2,0,0,0,0x81); info(22); command(1,22,1,0,0,0,0x81);
}
