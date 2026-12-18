#include <stdint.h>
/* naive bit-loop */
uint64_t hamming_naive(uint64_t a, uint64_t b){
    uint64_t x=a^b,c=0; while(x){c+=x&1;x>>=1;} return c;
}
/* SWAR popcount */
uint64_t hamming_swar(uint64_t a, uint64_t b){
    uint64_t x=a^b;
    x=x-((x>>1)&0x5555555555555555ULL);
    x=(x&0x3333333333333333ULL)+((x>>2)&0x3333333333333333ULL);
    x=(x+(x>>4))&0x0F0F0F0F0F0F0F0FULL;
    return (x*0x0101010101010101ULL)>>56;
}
