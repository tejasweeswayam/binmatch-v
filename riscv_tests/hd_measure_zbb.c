#include <stdint.h>
static inline uint64_t rdcycle(void){ uint64_t c; asm volatile("csrr %0, mcycle":"=r"(c)); return c; }

/* Zbb cpop-based 64-bit Hamming — fastest fair software */
static inline uint64_t hamming_cpop(uint64_t a, uint64_t b){
    uint64_t x = a ^ b, r;
    asm volatile("cpop %0, %1" : "=r"(r) : "r"(x));
    return r;
}
/* hd256 custom instruction */
static inline uint64_t hd256(uint64_t a, uint64_t b){
    uint64_t r; asm volatile(".insn r 0x0B,0x0,0x0,%0,%1,%2":"=r"(r):"r"(a),"r"(b)); return r;
}
#define N 1000
#define OUT ((volatile uint64_t*)0x80002000)
int main(void){
    uint64_t a=0xFFFFFFFFFFFFFFFFULL, b=0x0ULL;
    volatile uint64_t sink=0;
    uint64_t t0,t1,t2,t3;
    t0=rdcycle(); t1=rdcycle();
    uint64_t ov=t1-t0;

    t0=rdcycle();
    for(int i=0;i<N;i++) sink+=hamming_cpop(a,b);
    t1=rdcycle();
    uint64_t cpop_total=t1-t0;

    t2=rdcycle();
    for(int i=0;i<N;i++) sink+=hd256(a,b);
    t3=rdcycle();
    uint64_t hd_total=t3-t2;

    OUT[0]=ov;
    OUT[1]=cpop_total;
    OUT[2]=hd_total;
    OUT[3]=N;
    OUT[4]=hamming_cpop(a,b);  /* =64 */
    OUT[5]=hd256(a,b);         /* =64 */
    OUT[6]=0xC0FFEE;
    return 0;
}
