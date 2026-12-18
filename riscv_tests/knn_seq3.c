#include <stdint.h>
static inline uint32_t hd_knn(uint64_t a, uint64_t b, uint32_t state){
    uint64_t r;
    uint64_t aa=a, bb=b, ss=state;
    asm volatile(".insn r4 0x0B, 0x1, 0x0, %0, %1, %2, %3"
                 : "=r"(r) : "r"(aa), "r"(bb), "r"(ss));
    return (uint32_t)r;
}
#define OUT ((volatile uint64_t*)0x80002000)
int main(void){
    /* explicit distinct inputs, no ones()/mask trickery */
    volatile uint64_t A[4];
    A[0]=0x0003FFFFFFFFFFFFULL; /* popcount=50 */
    A[1]=0x000000003FFFFFFFULL; /* popcount=30 */
    A[2]=0x000000FFFFFFFFFFULL; /* popcount=40 */
    A[3]=0x0FFFFFFFFFFFFFFFULL; /* popcount=60 */
    volatile uint32_t st = 0xFFFFFFFFu;
    st = hd_knn(A[0],0,st); OUT[0]=st;
    st = hd_knn(A[1],0,st); OUT[1]=st;
    st = hd_knn(A[2],0,st); OUT[2]=st;
    st = hd_knn(A[3],0,st); OUT[3]=st;
    OUT[4]=0xC0FFEE;
    return 0;
}
