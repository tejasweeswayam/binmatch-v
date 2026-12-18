#include <stdint.h>
static inline uint64_t rd(void){ uint64_t c; asm volatile("csrr %0, mcycle":"=r"(c)); return c; }

/* software hd_knn: popcount(XOR) + top-2 update, returns packed state */
__attribute__((noinline)) uint64_t knn_sw(uint64_t a, uint64_t b, uint64_t state){
    uint64_t x=a^b;
    x=x-((x>>1)&0x5555555555555555ULL);
    x=(x&0x3333333333333333ULL)+((x>>2)&0x3333333333333333ULL);
    x=(x+(x>>4))&0x0F0F0F0F0F0F0F0FULL;
    uint64_t dist=(x*0x0101010101010101ULL)>>56;
    uint16_t best=(state>>16)&0xFFFF, second=state&0xFFFF;
    if(dist<best){ second=best; best=(uint16_t)dist; }
    else if(dist<second){ second=(uint16_t)dist; }
    return ((uint64_t)best<<16)|second;
}
#define OUT ((volatile uint64_t*)0x80002000)
int main(void){
    uint64_t a=0xFFFFFFFFFFFFFFFFULL,b=0x0ULL;
    uint64_t st=(0xFFFFULL<<16)|0xFFFFULL;
    volatile uint64_t s=0;
    uint64_t t0,t1;
    t0=rd(); t1=rd(); uint64_t ov=t1-t0;
    t0=rd(); s+=knn_sw(a,b,st); t1=rd(); uint64_t knn_c=t1-t0;
    OUT[0]=ov;
    OUT[1]=knn_c;
    OUT[2]=knn_sw(a,b,st);     /* expected: best=64 second=65535 -> 0x0040FFFF */
    OUT[3]=0xC0FFEE;
    return 0;
}
