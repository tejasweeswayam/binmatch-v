#include <stdint.h>
extern volatile uint64_t tohost;
static inline uint64_t hd256(uint64_t a, uint64_t b){
    uint64_t r; asm volatile(".insn r 0x0B,0x0,0x0,%0,%1,%2":"=r"(r):"r"(a),"r"(b)); return r;
}
int main(){
    uint64_t r = hd256(0xFFFFFFFFFFFFFFFFULL, 0x0ULL);
    *(volatile uint64_t*)0x80002000 = r;   // park result where we can dump it
    return (r==64)?0:1;
}
