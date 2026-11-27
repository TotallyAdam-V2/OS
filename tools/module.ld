ENTRY(module_main)
OUTPUT_FORMAT(binary)
OUTPUT_ARCH(i386:x86-64)

SECTIONS
{
    . = 0x70000;
    .text : { *(.text*) *(.rodata*) }
    .data : { *(.data*) }
    .bss  : { *(.bss*) *(COMMON) }
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
