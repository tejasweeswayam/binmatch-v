#include <stdint.h>

static inline uint64_t rd(void){ uint64_t c; asm volatile("csrr %0, mcycle":"=r"(c)); return c; }

/* prevent inlining so the call/measurement is clean */
__attribute__((noinline)) uint64_t hamming_naive(uint64_t a, uint64_t b){
    uint64_t x=a^b,c=0; while(x){c+=x&1;x>>=1;} return c;
}
__attribute__((noinline)) uint64_t hamming_swar(uint64_t a, uint64_t b){
    uint64_t x=a^b;
    x=x-((x>>1)&0x5555555555555555ULL);
    x=(x&0x3333333333333333ULL)+((x>>2)&0x3333333333333333ULL);
    x=(x+(x>>4))&0x0F0F0F0F0F0F0F0FULL;
    return (x*0x0101010101010101ULL)>>56;
}

#define OUT ((volatile uint64_t*)0x80002000)
int main(void){
    uint64_t a=0xFFFFFFFFFFFFFFFFULL, b=0x0ULL;   /* high bit set -> naive worst case */
    volatile uint64_t s=0;
    uint64_t t0,t1,t2,t3;

    t0=rd(); t1=rd();                 /* overhead: back-to-back csrr */
    uint64_t ov = t1-t0;

    t0=rd(); s+=hamming_naive(a,b); t1=rd();   /* naive: one call */
    uint64_t naive_c = t1-t0;

    t2=rd(); s+=hamming_swar(a,b); t3=rd();     /* swar: one call */
    uint64_t swar_c = t3-t2;

    OUT[0]=ov;
    OUT[1]=naive_c;
    OUT[2]=swar_c;
    OUT[3]=hamming_naive(a,b);   /* =64 */
    OUT[4]=hamming_swar(a,b);    /* =64 */
    OUT[5]=0xC0FFEE;
    return 0;
}
