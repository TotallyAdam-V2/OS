

    .section .text, "ax"
    .code64
    .globl _start
    .extern kernel_main
    .extern _bss_start
    .extern _kernel_end

_start:
    movw    $0x10, %ax
    movw    %ax, %ds
    movw    %ax, %es
    movw    %ax, %fs
    movw    %ax, %gs
    movw    %ax, %ss
    movq    $0x9FFF0, %rsp

    cld
    leaq    _bss_start(%rip), %rdi
    leaq    _kernel_end(%rip), %rcx
    subq    %rdi, %rcx
    xorl    %eax, %eax
    rep stosb

    call    kernel_main

1:
    hlt
    jmp     1b
