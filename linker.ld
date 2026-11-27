ENTRY(_start)
OUTPUT_FORMAT(elf64-x86-64)
OUTPUT_ARCH(i386:x86-64)

PHDRS
{
    kernel PT_LOAD FLAGS(7);
}

SECTIONS
{
    . = 0x100000;

    .text :
    {
        *(.text*)
    } :kernel

    .rodata :
    {
        *(.rodata*)
    } :kernel

    .data :
    {
        *(.data*)
    } :kernel

    .bss :
    {
        . = ALIGN(8);
        _bss_start = .;
        *(.bss*)
        *(COMMON)
    } :kernel

    _kernel_end = .;

    /DISCARD/ :
    {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
        *(.stack_sizes)
    }
}

ASSERT(_kernel_end < 0x200000, "kernel overlaps the page tables at 0x200000");
