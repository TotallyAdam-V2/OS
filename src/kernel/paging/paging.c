

#include "paging.h"
#include "config.h"
#include "string.h"
#include "types.h"

#define PAGE_ENTRIES 512u
#define PAGE_SIZE    4096u

static u64 *const pml4  = (u64 *)PML4_ADDR;
static u64 *const pdpt  = (u64 *)PDPT_ADDR;
static u64 *const pd    = (u64 *)PAGE_DIR_ADDR;
static u64 *const pt[4] = {
    (u64 *)PAGE_TBL_ADDR,
    (u64 *)(PAGE_TBL_ADDR + 0x1000u),
    (u64 *)(PAGE_TBL_ADDR + 0x2000u),
    (u64 *)(PAGE_TBL_ADDR + 0x3000u)
};

static void flush_tlb(void)
{
    u64 cr3;
    __asm__ volatile ("movq %%cr3, %0" : "=r"(cr3));
    __asm__ volatile ("movq %0, %%cr3" : : "r"(cr3) : "memory");
}

void paging_map_user(u64 addr, u64 size)
{
    if (size == 0) return;

    u64 first = addr / PAGE_SIZE;
    u64 last  = (addr + size - 1u) / PAGE_SIZE;
    for (u64 i = first; i <= last; i++) {
        u64 table = i / PAGE_ENTRIES;
        u64 index = i % PAGE_ENTRIES;
        if (table < 4)
            pt[table][index] = (i * PAGE_SIZE) | 0x07u;
    }
    flush_tlb();
}

void paging_init(void)
{

    pml4[0] = (u64)PDPT_ADDR  | 0x07u;
    pdpt[0] = (u64)PAGE_DIR_ADDR | 0x07u;

    for (u32 i = 0; i < 4; i++)
        pd[i] = (u64)(uintptr_t)pt[i] | 0x07u;

    for (u64 i = 0; i < 4u * PAGE_ENTRIES; i++) {
        u64 addr = i * PAGE_SIZE;
        if (addr < 0xA0000u) {
            u64 table = i / PAGE_ENTRIES;
            u64 index = i % PAGE_ENTRIES;
            pt[table][index] = addr | 0x03u;
        }
    }

    for (u64 a = USER_CODE_ADDR; a < 0x52000u; a += PAGE_SIZE)
        paging_map_user(a, PAGE_SIZE);
    for (u64 a = USER_STACK_BASE; a < 0x62000u; a += PAGE_SIZE)
        paging_map_user(a, PAGE_SIZE);

    pt[0][0xB8000u / PAGE_SIZE] = 0xB8000u | 0x03u;

    __asm__ volatile ("movq %0, %%cr3" : : "r"((u64)(uintptr_t)pml4) : "memory");
    flush_tlb();
}
