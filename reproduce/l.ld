OUTPUT_ARCH(riscv) ENTRY(_start)
SECTIONS { . = 0x80000000; .text.init : {*(.text.init)} . = 0x80003000; .text : {*(.text*)} . = ALIGN(4096); .tohost : {*(.tohost)} .data : {*(.rodata*) *(.srodata*) *(.data*) *(.sdata*)} .bss : {*(.sbss*) *(.bss*) *(COMMON)} }
