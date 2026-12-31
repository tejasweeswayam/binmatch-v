.section .text.init
.globl _start
_start:
 li t0,0x1e000
 csrs mstatus,t0
 la sp,_stk
 call main
 call dump
 li t0,1
 la t1,tohost
 sd t0,0(t1)
1: j 1b
.section .tohost,"aw",@progbits
.align 6
.globl tohost
tohost: .dword 0
.align 6
.globl fromhost
fromhost: .dword 0
.bss
.align 6
.space 65536
_stk:
