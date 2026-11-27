

    .section .bss
    .align 16
    .globl syscall_user_rsp
syscall_user_rsp:
    .quad 0

    .section .text
    .code64
    .globl syscall_entry
    .type syscall_entry, @function

syscall_entry:

    movq    %rsp, syscall_user_rsp(%rip)
    movq    $0x9FFF0, %rsp

    pushq   syscall_user_rsp(%rip)
    pushq   %r11
    pushq   %rcx
    pushq   %r15
    pushq   %r14
    pushq   %r13
    pushq   %r12
    pushq   %rbp
    pushq   %rbx
    pushq   %r9
    pushq   %r8
    pushq   %r10
    pushq   %rdx
    pushq   %rsi
    pushq   %rdi
    pushq   %rax

    movw    $0x10, %ax
    movw    %ax, %ds
    movw    %ax, %es
    movw    %ax, %fs
    movw    %ax, %gs

    movq    %rsp, %rdi
    call    syscall_dispatch
    movq    %rax, (%rsp)

    movw    $0x23, %ax
    movw    %ax, %ds
    movw    %ax, %es
    movw    %ax, %fs
    movw    %ax, %gs

    popq    %rax
    popq    %rdi
    popq    %rsi
    popq    %rdx
    popq    %r10
    popq    %r8
    popq    %r9
    popq    %rbx
    popq    %rbp
    popq    %r12
    popq    %r13
    popq    %r14
    popq    %r15

    movq    (%rsp), %rcx
    movq    8(%rsp), %r11
    movq    16(%rsp), %rsp
    sysretq
    .size syscall_entry, .-syscall_entry
