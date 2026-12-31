#include <stdint.h>
#include "descriptors.h"
#define OUT ((volatile uint64_t*)0x80002000)
#define RATIO_NUM 3
#define RATIO_DEN 4

static inline uint64_t rd_minstret(void){ uint64_t c; asm volatile("fence; csrr %0, minstret":"=r"(c)); return c; }

/* --- three 64-bit Hamming implementations, selected at compile time --- */
static inline uint64_t hd64_swar(uint64_t a, uint64_t b){
    uint64_t x=a^b;
    x=x-((x>>1)&0x5555555555555555ULL);
    x=(x&0x3333333333333333ULL)+((x>>2)&0x3333333333333333ULL);
    x=(x+(x>>4))&0x0F0F0F0F0F0F0F0FULL;
    return (x*0x0101010101010101ULL)>>56;
}
static inline uint64_t hd64_cpop(uint64_t a, uint64_t b){
    uint64_t r; asm volatile("cpop %0,%1":"=r"(r):"r"(a^b)); return r;   /* Zbb */
}
static inline uint64_t hd64_hw(uint64_t a, uint64_t b){
    uint64_t d; asm volatile(".insn r 0x0B,0x0,0x0,%0,%1,%2":"=r"(d):"r"(a),"r"(b)); return d;  /* Spike encoding */
}

#if   defined(USE_CPOP)
  #define HD64(a,b) hd64_cpop((a),(b))
#elif defined(USE_HW)
  #define HD64(a,b) hd64_hw((a),(b))
#else
  #define HD64(a,b) hd64_swar((a),(b))
#endif

static inline uint64_t hd256(const uint64_t q[4], const uint64_t t[4]){
    return HD64(q[0],t[0]) + HD64(q[1],t[1]) + HD64(q[2],t[2]) + HD64(q[3],t[3]);
}

static inline uint64_t cyc(void){uint64_t c;asm volatile("csrr %0,mcycle":"=r"(c));return c;}
#define QN NQ
static __attribute__((noinline)) uint64_t kern(uint64_t*sk);
int main(void){ uint64_t sk; uint64_t c0=cyc(),i0=rd_minstret(); uint64_t m=kern(&sk); uint64_t i1=rd_minstret(),c1=cyc(); OUT[0]=c1-c0;OUT[1]=i1-i0;OUT[2]=m;OUT[3]=sk;return 0;}
static __attribute__((noinline)) uint64_t kern(uint64_t*sk){
    uint64_t matches=0; volatile uint64_t sink=0;
    
    for(int qi=0; qi<QN; qi++){
        uint64_t best=~0ULL, second=~0ULL;
        for(int ti=0; ti<NT; ti++){
            uint64_t hd=hd256(QUERY_DESC[qi],TRAIN_DESC[ti]);
            if(hd<best){second=best;best=hd;} else if(hd<second){second=hd;}
        }
        if(best*RATIO_DEN < second*RATIO_NUM) matches++;
        sink+=best;
    }
    *sk=sink; return matches;
}
