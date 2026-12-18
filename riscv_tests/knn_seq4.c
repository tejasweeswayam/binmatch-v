#include <stdint.h>
/* force early-clobber on rd (=&r) so it can't alias any input register */
static inline uint32_t hd_knn(uint64_t a, uint64_t b, uint64_t state){
    uint64_t r;
    asm volatile(".insn r4 0x0B, 0x1, 0x0, %0, %1, %2, %3"
                 : "=&r"(r) : "r"(a), "r"(b), "r"(state));
    return (uint32_t)r;
}
#define OUT ((volatile uint64_t*)0x80002000)
int main(void){
    volatile uint64_t A0=0x0003FFFFFFFFFFFFULL,A1=0x000000003FFFFFFFULL,
                      A2=0x000000FFFFFFFFFFULL,A3=0x0FFFFFFFFFFFFFFFULL;
    uint64_t st=0xFFFFFFFFu;
    st=hd_knn(A0,0,st); OUT[0]=st;
    st=hd_knn(A1,0,st); OUT[1]=st;
    st=hd_knn(A2,0,st); OUT[2]=st;
    st=hd_knn(A3,0,st); OUT[3]=st;
    OUT[4]=0xC0FFEE;
    return 0;
}
