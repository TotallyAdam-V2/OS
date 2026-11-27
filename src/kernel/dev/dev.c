

#include "dev.h"
#include "panic.h"
#include "config.h"
#include "fat.h"
#include "vfs.h"
#include "gdt.h"
#include "heap.h"
#include "printf.h"
#include "serial.h"
#include "vga.h"
#include "timer.h"
#include "string.h"
#include "types.h"

#define DEV_CANARY_GOOD 0xCAFEBABEu
#define DEV_CANARY_BAD  0xDEADBEEFu

#define DEV_IDT_A_FIRST  32u
#define DEV_IDT_A_COUNT  96u
#define DEV_IDT_B_FIRST  129u
#define DEV_IDT_B_COUNT  127u
#define DEV_IDT_A_BYTES  (DEV_IDT_A_COUNT * 16u)
#define DEV_IDT_B_BYTES  (DEV_IDT_B_COUNT * 16u)

#define DEV_PT_FIRST     900u
#define DEV_PT_COUNT     4u
#define DEV_PD_FIRST     2u
#define DEV_PD_COUNT     2u

#define HALF_DEL_BASE    0x80000u
#define HALF_DEL_SIZE    0x1C000u

static volatile u32 dev_canary = DEV_CANARY_GOOD;
static int half_delete_stage;
static int dev_corruption_active;

static u8  idt_a_backup[DEV_IDT_A_BYTES];
static u8  idt_b_backup[DEV_IDT_B_BYTES];
static u64 pt_backup[DEV_PT_COUNT];
static u64 pd_backup[DEV_PD_COUNT];

static void dev_corrupt_vga(void)
{
    volatile u16 *v = (volatile u16 *)0xB8000u;

    for (u32 i = 0; i < 80u * 25u; i++) {
        u8 ch   = (u8)('A' + ((i * 7u) % 26u));
        u8 attr = (u8)(0x10u | ((i / 80u) % 7u));
        v[i] = (u16)(((u16)attr << 8) | ch);
    }
}

static void dev_corrupt_idt(void)
{
    volatile u8 *idt = (volatile u8 *)(uintptr_t)IDT_ADDR;

    kmemcpy(idt_a_backup, (const void *)(idt + DEV_IDT_A_FIRST * 16u),
            DEV_IDT_A_BYTES);
    kmemcpy(idt_b_backup, (const void *)(idt + DEV_IDT_B_FIRST * 16u),
            DEV_IDT_B_BYTES);

    kmemset((void *)(idt + DEV_IDT_A_FIRST * 16u), 0, DEV_IDT_A_BYTES);
    kmemset((void *)(idt + DEV_IDT_B_FIRST * 16u), 0, DEV_IDT_B_BYTES);
}

static void dev_restore_idt(void)
{
    volatile u8 *idt = (volatile u8 *)(uintptr_t)IDT_ADDR;

    kmemcpy((void *)(idt + DEV_IDT_A_FIRST * 16u), idt_a_backup,
            DEV_IDT_A_BYTES);
    kmemcpy((void *)(idt + DEV_IDT_B_FIRST * 16u), idt_b_backup,
            DEV_IDT_B_BYTES);
}

static void dev_corrupt_paging(void)
{
    volatile u64 *pt = (volatile u64 *)(uintptr_t)PAGE_TBL_ADDR;
    volatile u64 *pd = (volatile u64 *)(uintptr_t)PAGE_DIR_ADDR;

    for (u32 i = 0; i < DEV_PT_COUNT; i++) {
        pt_backup[i] = pt[DEV_PT_FIRST + i];
        pt[DEV_PT_FIRST + i] = 0;
    }
    for (u32 i = 0; i < DEV_PD_COUNT; i++) {
        pd_backup[i] = pd[DEV_PD_FIRST + i];
        pd[DEV_PD_FIRST + i] = 0;
    }
}

static void dev_restore_paging(void)
{
    volatile u64 *pt = (volatile u64 *)(uintptr_t)PAGE_TBL_ADDR;
    volatile u64 *pd = (volatile u64 *)(uintptr_t)PAGE_DIR_ADDR;

    for (u32 i = 0; i < DEV_PT_COUNT; i++)
        pt[DEV_PT_FIRST + i] = pt_backup[i];
    for (u32 i = 0; i < DEV_PD_COUNT; i++)
        pd[DEV_PD_FIRST + i] = pd_backup[i];
}

int dev_memory_half_delete(void)
{
    u32 half = HALF_DEL_SIZE / 2u;
    u32 start;

    if (half_delete_stage >= 2) {
        serial_printf("[DEV] scratch RAM bank is already fully deleted :D\r\n");
        return 2;
    }

    start = HALF_DEL_BASE + (half_delete_stage ? half : 0u);
    kmemset((void *)(uintptr_t)start, 0, half);
    half_delete_stage++;

    serial_printf("[DEV] casually deleted 0x%x bytes at 0x%x-0x%x :D\r\n",
                  half, start, start + half - 1u);
    vga_puts("[DEV] half the scratch RAM vanished. oops :D\n");
    return half_delete_stage;
}

int dev_memory_corrupt(int panic_after)
{
    dev_reset_corruption();
    u32 before = dev_canary;

    serial_printf("[DEV] injecting maximum survivable corruption...\r\n");

    dev_corrupt_vga();
    dev_corrupt_idt();
    dev_gdt_corrupt();
    dev_corrupt_paging();
    dev_fat_corrupt();
    dev_vfs_corrupt();
    dev_heap_corrupt();

    dev_canary = DEV_CANARY_BAD;
    dev_corruption_active = 1;

    serial_printf("[DEV] damaged VGA, IDT, GDT slack, page tables, FAT, VFS and heap\r\n");
    vga_puts("[DEV] MAX CORRUPTION - system limping, no fault taken\n");

    if (panic_after) {
        timer_delay_ms(600);
        panic_raise(PANIC_MEMORY_CORRUPTION, "memory_corruption dev test",
                    before, 0);
    }

    serial_printf("[DEV] no panic requested - continuing with corrupted state\r\n");
    return 0;
}

void dev_reset_corruption(void)
{
    if (!dev_corruption_active) return;

    dev_heap_restore();
    dev_vfs_restore();
    dev_fat_restore();
    dev_restore_paging();
    dev_gdt_restore();
    dev_restore_idt();

    dev_canary = DEV_CANARY_GOOD;
    dev_corruption_active = 0;
    serial_printf("[DEV] all injected corruption restored\r\n");
}
