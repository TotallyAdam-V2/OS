

    .section .boot, "ax"
    .code16
    .globl _start
_start:
    cli
    xorw    %ax, %ax
    movw    %ax, %ds
    movw    %ax, %es
    movw    %ax, %ss
    movw    $0x7C00, %sp

    movb    %dl, boot_drive
    movb    %dl, 0x7DF0

    xorb    %ah, %ah
    int     $0x13

    movb    $0x02, %ah
    movb    $16, %al
    movb    $0x00, %ch
    movb    $0x02, %cl
    movb    $0x00, %dh
    movb    boot_drive, %dl
    movw    $0x7E00, %bx
    int     $0x13
    jc      .Lhang

    cmpl    $0x53544332, 0x7E00
    jne     .Lhang

    ljmp    $0x0000, $0x7E04

.Lhang:
    hlt
    jmp     .Lhang

boot_drive:
    .byte   0

    .org    510
    .word   0xAA55
