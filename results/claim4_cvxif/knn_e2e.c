#include <stdint.h>

/* hd_knn: opcode 0x0B, funct3=0x1, three source regs (rs1,rs2,rs3).
   Try R4-type encoding first (rd, rs1, rs2, rs3). */
static inline uint64_t hd_knn(uint64_t a, uint64_t b, uint64_t state){
    uint64_t r;
    asm volatile(".insn r4 0x0B, 0x1, 0x0, %0, %1, %2, %3"
                 : "=r"(r) : "r"(a), "r"(b), "r"(state));
    return r;
}

#define OUT ((volatile uint64_t*)0x80002000)
int main(void){
    uint64_t a = 0xFFFFFFFFFFFFFFFFULL;   /* dist(a,b) = 64 */
    uint64_t b = 0x0ULL;
    uint64_t st = (0xFFFFULL << 16) | 0xFFFFULL;  /* best=second=0xFFFF */

    uint64_t result = hd_knn(a, b, st);

    OUT[0] = result;      /* expect 0x0040FFFF (best=64, second=65535) */
    OUT[1] = 0xC0FFEE;
    return (result == 0x0040FFFFULL) ? 0 : 1;
}
