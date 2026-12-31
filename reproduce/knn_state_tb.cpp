#include <cstdint>
#include <cstdio>
#include <random>
#include <initializer_list>
#include "Vhd_knn_core.h"
int main(){Vhd_knn_core d; std::mt19937_64 g(42); long bad=0,n=0,c[3]={0,0,0};
 for(int s=0;s<1000;s++){uint32_t hw=0xFFFFFFFF;uint32_t b=65535,sec=65535;
  for(int i=0;i<100;i++){uint64_t x=g(),y=g();
   uint32_t k=__builtin_popcountll(x^y);
   d.chunk_a=x;d.chunk_b=y;d.state_in=hw;d.eval();hw=d.state_out;
   if(k<b){sec=b;b=k;c[0]++;}else if(k<sec){sec=k;c[1]++;}else c[2]++;
   n++; if(hw!=((b<<16)|sec)||d.dist_out!=k)bad++;}}
 // exhaustive tracker: new dist 0..64 vs all best<=second in 0..64 plus sentinel
 long en=0,eb=0; for(int k=0;k<=64;k++)for(int b=0;b<=65;b++)for(int s=b;s<=65;s++){uint32_t B=b==65?65535:b,S=s==65?65535:s;
  uint64_t x=k==64?~0ull:((1ull<<k)-1);d.chunk_a=x;d.chunk_b=0;d.state_in=(B<<16)|S;d.eval();
  uint32_t o=(uint32_t)k<B?((uint32_t)k<<16|B):(uint32_t)k<S?(B<<16|k):(B<<16|S);en++;eb+=(o!=d.state_out);}
 printf("KNN state_out sequential: %ld checks, %ld mismatches (new-best %ld, new-second %ld, unchanged %ld)\nKNN exhaustive tracker: %ld states, %ld mismatches\n",n,bad,c[0],c[1],c[2],en,eb);}
