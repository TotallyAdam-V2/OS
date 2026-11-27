

    .section .text
    .code64
    .globl restore_user_context
    .type restore_user_context, @function
restore_user_context:
    movq    %rdi, %rbp

    pushq   136(%rbp)
    pushq   128(%rbp)
    pushq   120(%rbp)
    pushq   112(%rbp)
    pushq   104(%rbp)

    pushq   96(%rbp)
    pushq   88(%rbp)
    pushq   80(%rbp)
    pushq   72(%rbp)
    pushq   64(%rbp)
    pushq   56(%rbp)
    pushq   48(%rbp)
    pushq   40(%rbp)
    pushq   32(%rbp)
    pushq   24(%rbp)
    pushq   16(%rbp)
    pushq   8(%rbp)
    pushq   0(%rbp)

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

    iretq
    .size restore_user_context, .-restore_user_context
