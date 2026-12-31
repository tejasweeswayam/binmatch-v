#include <stdint.h>
extern volatile uint64_t tohost,fromhost;
static void pc(char c){ while(tohost); tohost=(1ull<<56)|(1ull<<48)|(uint8_t)c; while(tohost); }
void dump(void){ volatile uint64_t*o=(void*)0x80002000; for(int i=0;i<3;i++){ uint64_t v=o[i]; char b[24];int n=0; do{b[n++]='0'+v%10;v/=10;}while(v); while(n)pc(b[--n]); pc(' ');} pc('\n'); }
