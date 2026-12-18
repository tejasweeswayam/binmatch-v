#include <stdint.h>
static inline uint64_t hd_knn(uint64_t a, uint64_t b, uint64_t state){
    uint64_t r; asm volatile(".insn r4 0x0B, 0x1, 0x0, %0, %1, %2, %3"
                 : "=r"(r) : "r"(a), "r"(b), "r"(state)); return r;
}
#define OUT ((volatile uint64_t*)0x80002000)
static uint64_t ones(int n){ return (n>=64)? ~0ULL : ((1ULL<<n)-1); }
int main(void){
    uint64_t b=0;
    int seq[4]={50,30,40,60};
    uint64_t st=(0xFFFFULL<<16)|0xFFFFULL;
    /* record state after EACH call so we see where threading breaks */
    st = hd_knn(ones(seq[0]),b,st) & 0xFFFFFFFFULL; OUT[0]=st;
    st = hd_knn(ones(seq[1]),b,st) & 0xFFFFFFFFULL; OUT[1]=st;
    st = hd_knn(ones(seq[2]),b,st) & 0xFFFFFFFFULL; OUT[2]=st;
    st = hd_knn(ones(seq[3]),b,st) & 0xFFFFFFFFULL; OUT[3]=st;
    OUT[4]=0xC0FFEE;
    return 0;
}
