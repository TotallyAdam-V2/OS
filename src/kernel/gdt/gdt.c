

#include "gdt.h"
#include "config.h"
#include "string.h"
#include "types.h"

typedef struct {
    u8 bytes[8];
} __attribute__((packed)) gdt_entry_t;

typedef struct {
    u16 limit;
    u64 base;
} __attribute__((packed)) gdtr_t;

typedef struct {
    u32 reserved0;
    u64 rsp0, rsp1, rsp2;
    u64 ist[7];
    u64 reserved1;
    u16 reserved2;
    u16 iomap_base;
    u8  reserved3[10];
} __attribute__((packed)) tss_t;

static gdt_entry_t gdt[9];
static tss_t tss;
static const gdtr_t gdtr __attribute__((aligned(16))) = {
    sizeof(gdt) - 1, (u64)(uintptr_t)&gdt
};

extern void syscall_entry(void);

static void set_entry(gdt_entry_t *e, u64 base, u64 limit,
                      u8 access, u8 flags)
{
    e->bytes[0] = (u8)(limit & 0xFF);
    e->bytes[1] = (u8)((limit >> 8) & 0xFF);
    e->bytes[2] = (u8)(base & 0xFF);
    e->bytes[3] = (u8)((base >> 8) & 0xFF);
    e->bytes[4] = (u8)((base >> 16) & 0xFF);
    e->bytes[5] = access;
    e->bytes[6] = (u8)((flags & 0xF0) | ((limit >> 16) & 0x0F));
    e->bytes[7] = (u8)((base >> 24) & 0xFF);
}

void gdt_init(void)
{
    kmemset(gdt, 0, sizeof(gdt));
    kmemset(&tss, 0, sizeof(tss));

    set_entry(&gdt[1], 0, 0xFFFFF, 0x9A, 0xA0);
    set_entry(&gdt[2], 0, 0xFFFFF, 0x92, 0xC0);
    set_entry(&gdt[3], 0, 0xFFFFF, 0xFA, 0xA0);
    set_entry(&gdt[4], 0, 0xFFFFF, 0xF2, 0xC0);

    tss.rsp0 = KERNEL_STACK_TOP;
    tss.ist[0] = KERNEL_STACK_TOP;
    tss.iomap_base = (u16)sizeof(tss);

    u64 tss_base = (u64)(uintptr_t)&tss;
    set_entry(&gdt[5], tss_base, sizeof(tss) - 1, 0x89, 0x00);
    *(u64 *)&gdt[6] = tss_base >> 32;

    __asm__ volatile ("lgdt %0" : : "m"(gdtr));

    u16 sel = TSS_SEL;
    __asm__ volatile ("ltr %w0" : : "r"(sel));
}

void syscall_msr_init(void)
{
    u32 lo, hi;

    u64 star = ((u64)(USER_CS - 8u) << 48) | ((u64)KERNEL_CS << 32);
    lo = (u32)star;
    hi = (u32)(star >> 32);
    __asm__ volatile ("wrmsr" : : "c"(0xC0000081u), "a"(lo), "d"(hi));

    lo = (u32)(u64)(uintptr_t)&syscall_entry;
    hi = (u32)(((u64)(uintptr_t)&syscall_entry) >> 32);
    __asm__ volatile ("wrmsr" : : "c"(0xC0000082u), "a"(lo), "d"(hi));

    __asm__ volatile ("wrmsr" : : "c"(0xC0000084u), "a"(0x200u), "d"(0u));

    __asm__ volatile ("rdmsr" : "=a"(lo), "=d"(hi) : "c"(0xC0000080u));
    lo |= 0x101u;
    __asm__ volatile ("wrmsr" : : "c"(0xC0000080u), "a"(lo), "d"(hi));
}

#define DEV_GDT_SLOTS 2u
#define DEV_GDT_BYTES (DEV_GDT_SLOTS * 8u)

static u8 dev_gdt_backup[DEV_GDT_BYTES];
static int dev_gdt_corrupted;

void dev_gdt_corrupt(void)
{
    kmemcpy(dev_gdt_backup, &gdt[7], DEV_GDT_BYTES);
    kmemset(&gdt[7], 0xA5, DEV_GDT_BYTES);
    dev_gdt_corrupted = 1;
}

void dev_gdt_restore(void)
{
    if (!dev_gdt_corrupted) return;
    kmemcpy(&gdt[7], dev_gdt_backup, DEV_GDT_BYTES);
    dev_gdt_corrupted = 0;
}
