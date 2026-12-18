#include <stdint.h>
#define OUT ((volatile uint64_t*)0x80002000)
int main(void){
    uint64_t x = 0xFFFFFFFFFFFFFFFFULL;
    uint64_t r;
    asm volatile("cpop %0, %1" : "=r"(r) : "r"(x));  // expect 64
    OUT[0] = r;
    OUT[1] = 0xC0FFEE;
    return 0;
}
