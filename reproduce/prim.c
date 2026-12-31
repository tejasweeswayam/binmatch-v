#include <stdint.h>
#define OUT ((volatile uint64_t*)0x80002000)
#define R8(x) x x x x x x x x
#define CP(d,a,b) "xor t0," a "," b "\n cpop " d ",t0\n"
#define HW(d,a,b) ".insn r 0x0B,0,0," d "," a "," b "\n"
#define T(k,BODY) { uint64_t c0,c1,a=0x0123456789abcdefULL,b=0xfedcba9876543210ULL; for(int w=0;w<3;w++) asm volatile(".option push\n.option norvc\n.balign 64\n mv t1,%2\n mv t2,%3\n fence\n csrr %0,mcycle\n" R8(R8(BODY)) " mv t3,t1\n csrr %1,mcycle\n.option pop\n":"=&r"(c0),"=&r"(c1):"r"(a),"r"(b):"t0","t1","t2","t3","t4"); OUT[k]=c1-c0; }
int main(void){
 T(0,CP("t4","t1","t2")) T(1,HW("t4","t1","t2"))
 T(2,CP("t1","t1","t2")) T(3,HW("t1","t1","t2"))
 T(4,"nop\n") return 0;}
