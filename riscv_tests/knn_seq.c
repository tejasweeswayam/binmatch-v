#include <stdint.h>
static inline uint64_t hd_knn(uint64_t a, uint64_t b, uint64_t state){
    uint64_t r; asm volatile(".insn r4 0x0B, 0x1, 0x0, %0, %1, %2, %3"
                 : "=r"(r) : "r"(a), "r"(b), "r"(state)); return r;
}
#define OUT ((volatile uint64_t*)0x80002000)

/* Build inputs whose dist(a,b)=popcount(a^b) hits a known sequence.
   b=0 always, so dist = popcount(a). Choose a with 1s = desired distance. */
static uint64_t ones(int n){ return (n>=64)? ~0ULL : ((1ULL<<n)-1); }

int main(void){
    uint64_t b=0;
    /* distance sequence designed to hit all 3 FSM branches:
       start best=second=0xFFFF (sentinel)
       d=50: 50<best -> best=50, second=0xFFFF        (branch 1)
       d=30: 30<50   -> best=30, second=50            (branch 1 again, shifts)
       d=40: 40<30? no; 40<50? yes -> second=40       (branch 2)  <-- KEY untested path
       d=60: 60<30? no; 60<40? no  -> unchanged       (branch 3)  <-- KEY untested path
       expected final: best=30, second=40  -> 0x001E0028
    */
    int seq[4] = {50,30,40,60};
    uint64_t st = (0xFFFFULL<<16)|0xFFFFULL;
    for(int i=0;i<4;i++){
        st = hd_knn(ones(seq[i]), b, st) & 0xFFFFFFFFULL;
    }
    OUT[0]=st;                 /* expect 0x001E0028: best=30(0x1E), second=40(0x28) */
    OUT[1]=0xC0FFEE;
    /* software reference */
    uint16_t best=0xFFFF, second=0xFFFF;
    for(int i=0;i<4;i++){
        uint16_t d=seq[i];
        if(d<best){second=best;best=d;} else if(d<second){second=d;}
    }
    OUT[2]=((uint64_t)best<<16)|second;   /* independent expected value */
    OUT[3]=(st==(((uint64_t)best<<16)|second)) ? 0x600D : 0xBAD;
    return 0;
}
