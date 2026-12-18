#include <stdint.h>
static inline uint64_t hd256(uint64_t a, uint64_t b){
    uint64_t r; asm volatile(".insn r 0x0B,0x0,0x0,%0,%1,%2":"=r"(r):"r"(a),"r"(b)); return r;
}
#define OUT ((volatile uint64_t *)0x80002000)
int main(void){
    uint64_t acc = 0;
    for (int i = 0; i < 16; i++) acc += hd256(0xDEADBEEFCAFEF00DULL + i, 0x0123456789ABCDEFULL);
    OUT[0] = acc;
    OUT[1] = 0xC0FFEE;
    return 0;
}
