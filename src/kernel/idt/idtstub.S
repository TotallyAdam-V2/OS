

    .section .text
    .code64

.macro ISR num
    .globl isr_\num
isr_\num:
    pushq   $0
    pushq   $\num
    movq    %rsp, %rdi
    andq    $-16, %rsp
    call    exception_handler
    hlt
.endm

.macro ISR_ERR num
    .globl isr_\num
isr_\num:
    pushq   $\num
    movq    %rsp, %rdi
    andq    $-16, %rsp
    call    exception_handler
    hlt
.endm

    ISR 0
    ISR 1
    ISR 2
    ISR 3
    ISR 4
    ISR 5
    ISR 6
    ISR 7
    ISR_ERR 8
    ISR 9
    ISR_ERR 10
    ISR_ERR 11
    ISR_ERR 12
    ISR_ERR 13
    ISR_ERR 14
    ISR 15
    ISR 16
    ISR_ERR 17
    ISR 18
    ISR 19
    ISR 20
    ISR 21
    ISR 22
    ISR 23
    ISR 24
    ISR 25
    ISR 26
    ISR 27
    ISR 28
    ISR 29
    ISR 30
    ISR 31

    .globl isr_stubs
isr_stubs:
    .quad isr_0,  isr_1,  isr_2,  isr_3,  isr_4,  isr_5,  isr_6,  isr_7
    .quad isr_8,  isr_9,  isr_10, isr_11, isr_12, isr_13, isr_14, isr_15
    .quad isr_16, isr_17, isr_18, isr_19, isr_20, isr_21, isr_22, isr_23
    .quad isr_24, isr_25, isr_26, isr_27, isr_28, isr_29, isr_30, isr_31

    .globl isr_default
isr_default:
    pushq   $0
    pushq   $-1
    movq    %rsp, %rdi
    andq    $-16, %rsp
    call    exception_handler
    hlt
