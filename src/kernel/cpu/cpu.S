

    .section .text
    .code64
    .globl capture_regs
    .type capture_regs, @function

capture_regs:
    pushfq
    pushq   %rax
    pushq   %rbx
    pushq   %rcx
    pushq   %rdx
    pushq   %rsi
    pushq   %rdi
    pushq   %rbp

    movq    8(%rsp), %rdi

    movq    48(%rsp), %rax
    movq    %rax, 0(%rdi)
    movq    40(%rsp), %rax
    movq    %rax, 8(%rdi)
    movq    32(%rsp), %rax
    movq    %rax, 16(%rdi)
    movq    24(%rsp), %rax
    movq    %rax, 24(%rdi)
    movq    16(%rsp), %rax
    movq    %rax, 32(%rdi)
    movq    8(%rsp), %rax
    movq    %rax, 40(%rdi)
    movq    0(%rsp), %rax
    movq    %rax, 48(%rdi)
    leaq    64(%rsp), %rax
    movq    %rax, 56(%rdi)
    movq    56(%rsp), %rax
    movq    %rax, 64(%rdi)

    movq    %cr0, %rax
    movq    %rax, 72(%rdi)
    movq    %cr2, %rax
    movq    %rax, 80(%rdi)
    movq    %cr3, %rax
    movq    %rax, 88(%rdi)

    movw    %cs, 96(%rdi)
    movw    %ds, 98(%rdi)
    movw    %es, 100(%rdi)
    movw    %fs, 102(%rdi)
    movw    %gs, 104(%rdi)
    movw    %ss, 106(%rdi)
    sgdt    108(%rdi)

    popq    %rbp
    popq    %rdi
    popq    %rsi
    popq    %rdx
    popq    %rcx
    popq    %rbx
    popq    %rax
    popfq
    ret
    .size capture_regs, .-capture_regs
