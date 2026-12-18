#include <stdint.h>
static inline uint64_t hd256(uint64_t a, uint64_t b){
    uint64_t r; asm volatile(".insn r 0x0B,0x0,0x0,%0,%1,%2":"=r"(r):"r"(a),"r"(b)); return r;
}
#define OUT ((volatile uint64_t *)0x80002000)
int main(void){
    uint64_t r = hd256(0xFFFFFFFFFFFFFFFFULL, 0x0ULL);  /* expect 64 */
    OUT[0] = r;
    OUT[1] = 0xC0FFEE;
    return 0;
}
