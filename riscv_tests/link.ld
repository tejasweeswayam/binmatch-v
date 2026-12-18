OUTPUT_ARCH(riscv)
ENTRY(_start)

SECTIONS {
    . = 0x80000000;
    
    .text : {
        *(.text.startup)
        *(.text*)
    }

    .data ALIGN(0x1000) : {
        *(.data*)
        *(.rodata*)
        *(.sdata*)
    }

    .bss ALIGN(0x1000) : {
        *(.bss*)
        *(.sbss*)
    }

    .tohost ALIGN(0x1000) : {
        PROVIDE(tohost = .);
        LONG(0);
        PROVIDE(fromhost = .);
        LONG(0);
    }

    .stack ALIGN(0x1000) : {
        . = . + 0x10000;
        PROVIDE(_stack_top = .);
    }
}
