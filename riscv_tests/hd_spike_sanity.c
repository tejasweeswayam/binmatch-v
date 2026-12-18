#include <stdint.h>
#define OUT ((volatile uint64_t*)0x80002000)

static inline uint64_t hd256_insn(uint64_t a, uint64_t b){
    uint64_t d;
    asm volatile (".insn r 0x0B, 0x7, 0x0, %0, %1, %2" : "=r"(d) : "r"(a), "r"(b));
    return d;
}

int main(void){
    uint64_t a=0xFFFFFFFFFFFFFFFFULL, b=0x0ULL;   /* expect 64 */
    OUT[0]=hd256_insn(a,b);
    OUT[1]=0xC0FFEE;
    return 0;
}
