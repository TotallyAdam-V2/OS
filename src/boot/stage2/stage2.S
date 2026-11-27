

#define FS_LBA        160
#define ELF_BUF_BASE  0x20000
#define ELF_BUF_SEG   0x2000
#define VESA_INFO     0x8E00
#define BOOT_INFO     0x9000

    .section .boot, "ax"
    .code16
    .long   0x53544332
_stage2_start:
    cli
    xorw    %ax, %ax
    movw    %ax, %ds
    movw    %ax, %es
    movw    %ax, %ss
    movw    $0x7C00, %sp

    inb     $0x92, %al
    orb     $2, %al
    outb    %al, $0x92

    movw    $0x4F02, %ax
    movw    $0x4118, %bx
    int     $0x10
    testw   $0x004F, %ax
    jz      1f
    movw    $0x4F02, %ax
    movw    $0x0118, %bx
    int     $0x10
1:
    movw    $0x4F01, %ax
    movw    $0x0118, %cx
    movw    $VESA_INFO, %di
    int     $0x10

    movl    $0, BOOT_INFO + 4
    movl    VESA_INFO + 0x28, %eax
    movl    %eax, BOOT_INFO + 0
    movzwl  VESA_INFO + 0x10, %eax
    movl    %eax, BOOT_INFO + 8
    movzwl  VESA_INFO + 0x12, %eax
    movw    %ax, BOOT_INFO + 12
    movzwl  VESA_INFO + 0x14, %eax
    movw    %ax, BOOT_INFO + 14
    movzbl  VESA_INFO + 0x19, %eax
    movw    %ax, BOOT_INFO + 16
    movl    $0x46424F4F, BOOT_INFO + 20

    movl    $FS_LBA, %eax
    call    read_to_8A00

    movzwl  0x8A0E, %eax
    movl    %eax, bpb_reserved
    movzbl  0x8A10, %eax
    movl    %eax, bpb_fatcount
    movl    0x8A24, %eax
    movl    %eax, bpb_fatsz
    movl    0x8A2C, %eax
    movl    %eax, bpb_root
    movzbl  0x8A0D, %eax
    movl    %eax, bpb_spc

    movl    bpb_reserved, %ebx
    movl    bpb_fatcount, %eax
    movl    bpb_fatsz, %ecx
    mull    %ecx
    addl    %ebx, %eax
    movl    %eax, data_start

    movl    bpb_root, %eax
    subl    $2, %eax
    movl    bpb_spc, %ecx
    mull    %ecx
    addl    data_start, %eax
    addl    $FS_LBA, %eax
    call    read_to_8A00

    cld
    movw    $0x8A00, %si
    movw    $16, %dx
scan_loop:
    movb    (%si), %al
    testb   %al, %al
    jz      .Lhang
    cmpb    $0xE5, %al
    je      scan_next
    pushl   %esi
    movw    $kernel_name, %di
    movw    $11, %cx
    repe    cmpsb
    popl    %esi
    je      found_kernel
scan_next:
    addw    $32, %si
    decw    %dx
    jnz     scan_loop
    jmp     .Lhang

found_kernel:
    movzwl  0x1A(%si), %eax
    movzwl  0x14(%si), %ebx
    shll    $16, %ebx
    orl     %ebx, %eax
    movl    %eax, file_cluster
    movl    0x1C(%si), %eax
    movl    %eax, file_size
    addl    $511, %eax
    shrl    $9, %eax
    movl    %eax, cluster_count

    movl    bpb_reserved, %eax
    addl    $FS_LBA, %eax
    movl    %eax, fat0_lba

    xorl    %edi, %edi
load_loop:
    movl    file_cluster, %eax
    subl    $2, %eax
    movl    bpb_spc, %ecx
    mull    %ecx
    addl    data_start, %eax
    addl    $FS_LBA, %eax
    movl    %eax, current_lba

    movl    %edi, %eax
    shrl    $5, %eax
    shll    $10, %eax
    addl    $ELF_BUF_SEG, %eax
    movw    %ax, dap_seg
    movl    %edi, %eax
    andl    $31, %eax
    shll    $9, %eax
    movw    %ax, dap_off

    movl    current_lba, %eax
    movl    %eax, dap_lba
    call    do_read

    movl    file_cluster, %eax
    shrl    $7, %eax
    addl    fat0_lba, %eax
    call    read_to_8C00
    movl    file_cluster, %eax
    andl    $127, %eax
    shll    $2, %eax
    movl    $0x8C00, %ebx
    addl    %eax, %ebx
    movl    (%ebx), %eax
    andl    $0x0FFFFFFF, %eax
    movl    %eax, file_cluster

    incl    %edi
    cmpl    %edi, cluster_count
    ja      load_loop

    lgdt    gdtr32
    movl    %cr0, %eax
    orl     $1, %eax
    movl    %eax, %cr0
    .byte   0x66, 0xEA
    .long   pm_entry
    .word   0x08

read_to_8A00:
    movl    %eax, dap_lba
    movw    $0, dap_seg
    movw    $0x8A00, dap_off
    jmp     do_read

read_to_8C00:
    movl    %eax, dap_lba
    movw    $0, dap_seg
    movw    $0x8C00, dap_off

do_read:
    movb    0x7DF0, %dl
    movw    $0x4200, %ax
    movw    $dap, %si
    int     $0x13
    jc      .Lhang
    ret

.Lhang:
    hlt
    jmp     .Lhang

kernel_name:
    .ascii "KERNEL  ELF"

    .align  16
gdtr32:
    .word   gdt32_end - gdt32 - 1
    .long   gdt32
gdt32:
    .quad   0x0000000000000000
    .quad   0x00CF9A000000FFFF
    .quad   0x00CF92000000FFFF
gdt32_end:

    .align  16
dap:
    .byte   16, 0
    .word   1
dap_off:
    .word   0
dap_seg:
    .word   0
dap_lba:
    .quad   0

bpb_reserved:
    .long   0
bpb_fatcount:
    .long   0
bpb_fatsz:
    .long   0
bpb_root:
    .long   0
bpb_spc:
    .long   0
data_start:
    .long   0
fat0_lba:
    .long   0
file_cluster:
    .long   0
file_size:
    .long   0
cluster_count:
    .long   0
current_lba:
    .long   0

    .code32
pm_entry:
    movw    $0x10, %ax
    movw    %ax, %ds
    movw    %ax, %es
    movw    %ax, %fs
    movw    %ax, %gs
    movw    %ax, %ss
    movl    $0x9FFF0, %esp
    cld

    movl    $ELF_BUF_BASE, %ebp
    cmpl    $0x464C457F, (%ebp)
    jne     hang32

    movl    0x18(%ebp), %eax
    movl    %eax, kernel_entry_addr
    movzwl  0x36(%ebp), %eax
    movl    %eax, ph_ent
    movzwl  0x38(%ebp), %eax
    movl    %eax, ph_count
    movl    0x20(%ebp), %ebx

ph_loop:
    cmpl    $0, ph_count
    je      build_pages
    leal    (%ebp,%ebx), %edi
    cmpl    $1, (%edi)
    jne     ph_next

    movl    40(%edi), %eax
    subl    32(%edi), %eax
    movl    %eax, bss_bytes
    movl    32(%edi), %ecx
    movl    8(%edi), %esi
    addl    %ebp, %esi
    movl    16(%edi), %edi
    rep     movsb

    movl    bss_bytes, %ecx
    testl   %ecx, %ecx
    je      ph_next
    xorl    %eax, %eax
    rep     stosb

ph_next:
    addl    ph_ent, %ebx
    decl    ph_count
    jmp     ph_loop

build_pages:

    movl    $0x200000, %edi
    movl    $(8 * 1024), %ecx
    xorl    %eax, %eax
    rep     stosl

    movl    $0x201007, 0x200000
    movl    $0x202007, 0x201000
    movl    $0x202007, 0x201008
    movl    $0x202007, 0x201010
    movl    $0x202007, 0x201018

    movl    $0x203000, %esi
    xorl    %ecx, %ecx
1:
    movl    %esi, %eax
    orl     $7, %eax
    movl    %eax, 0x202000(,%ecx,8)
    addl    $0x1000, %esi
    incl    %ecx
    cmpl    $4, %ecx
    jb      1b

    movl    $0x203000, %edi
    xorl    %ebp, %ebp
    movl    $2048, %ecx
2:
    movl    %ebp, %eax
    orl     $3, %eax
    movl    %eax, (%edi)
    addl    $8, %edi
    addl    $0x1000, %ebp
    loop    2b

    movl    BOOT_INFO + 0, %eax
    shrl    $21, %eax
    andl    $0x1FF, %eax
    movl    $0x207007, 0x202000(,%eax,8)
    incl    %eax
    movl    $0x208007, 0x202000(,%eax,8)
    movl    $0x207000, %edi
    movl    BOOT_INFO + 0, %eax
    movl    $1024, %ecx
3:
    movl    %eax, %edx
    orl     $3, %edx
    movl    %edx, (%edi)
    addl    $8, %edi
    addl    $0x1000, %eax
    loop    3b

    movl    %cr4, %eax
    orl     $0x20, %eax
    movl    %eax, %cr4

    movl    $0xC0000080, %ecx
    rdmsr
    orl     $0x100, %eax
    wrmsr

    movl    $0x200000, %eax
    movl    %eax, %cr3

    movl    %cr0, %eax
    orl     $0x80000001, %eax
    movl    %eax, %cr0

    lgdt    gdtr64
    ljmp    *kernel_ptr

hang32:
    hlt
    jmp     hang32

    .align  16
gdtr64:
    .word   gdt64_end - gdt64 - 1
    .long   gdt64
gdt64:
    .quad   0x0000000000000000
    .quad   0x00AF9A000000FFFF
    .quad   0x00CF92000000FFFF
gdt64_end:

    .align  8
kernel_ptr:
kernel_entry_addr:
    .long   0
    .word   0x08

    .align  4
ph_ent:
    .long   0
ph_count:
    .long   0
bss_bytes:
    .long   0