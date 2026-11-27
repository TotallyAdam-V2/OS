#ifndef OS_CONFIG_H
#define OS_CONFIG_H

#define KERNEL_CS   0x08u
#define KERNEL_DS   0x10u
#define USER_CS     0x1Bu
#define USER_DS     0x23u
#define TSS_SEL     0x28u

#define IDT_ADDR        0x1000u
#define IDT_COUNT       256u
#define PML4_ADDR       0x200000u
#define PDPT_ADDR       0x201000u
#define PAGE_DIR_ADDR   0x202000u
#define PAGE_TBL_ADDR   0x203000u

#define USER_CODE_ADDR   0x40000u
#define APP_LOAD_ADDR    0x48000u
#define USER_DATA_ADDR   0x50000u
#define USER_STACK_BASE  0x60000u
#define USER_STACK_TOP   0x61000u
#define APP_STACK_BASE   0x50000u
#define APP_STACK_TOP    0x51000u
#define MODULE_LOAD_ADDR 0x70000u
#define KERNEL_STACK_TOP 0x9FFF0u

#define FS_START_LBA    160u
#define FS_ROOT_CLUSTER 2u

#define SYSCALL_VECTOR 0x80u

#endif
