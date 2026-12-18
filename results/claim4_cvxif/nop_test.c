#include <stdint.h>
#define OUT ((volatile uint64_t *)0x80002000)
int main(void){ OUT[0]=0x1234; OUT[1]=0xC0FFEE; return 0; }
