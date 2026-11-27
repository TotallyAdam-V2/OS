

    .section .bss
    .align 16
    .globl panic_code
panic_code:
    .quad 0

    .globl panic_recover_esp
panic_recover_esp:
    .quad 0

    .globl panic_count
panic_count:
    .quad 0

    .section .text
    .code64
    .globl panic
    .type panic, @function
panic:
    cli
    movq    %rdi, panic_code(%rip)
    movq    panic_recover_esp(%rip), %rsp
    jmp     kernel_recovery
    .size panic, .-panic

    .globl kernel_recovery
    .type kernel_recovery, @function
kernel_recovery:
    movw    $0x10, %ax
    movw    %ax, %ds
    movw    %ax, %es
    movw    %ax, %fs
    movw    %ax, %gs

    movq    panic_code(%rip), %rdi
    call    panic_recovery

1:
    hlt
    jmp     1b
    .size kernel_recovery, .-kernel_recovery
