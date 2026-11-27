

#include "idt.h"
#include "config.h"
#include "panic.h"
#include "printf.h"
#include "string.h"
#include "types.h"

typedef struct {
    u16 offset_low;
    u16 selector;
    u8  ist;
    u8  type_attr;
    u16 offset_mid;
    u32 offset_high;
    u32 reserved;
} __attribute__((packed)) idt_entry_t;

typedef struct {
    u16 limit;
    u64 base;
} __attribute__((packed)) idtr_t;

extern u64 isr_stubs[32];
extern void isr_default(void);
extern void syscall_entry(void);

static idt_entry_t *const idt = (idt_entry_t *)(uintptr_t)IDT_ADDR;

static const idtr_t idtr __attribute__((aligned(16))) = {
    IDT_COUNT * 16 - 1,
    IDT_ADDR
};

static void set_gate(u32 index, u64 handler, u8 type_attr, u8 ist)
{
    idt[index].offset_low  = (u16)(handler & 0xFFFFu);
    idt[index].selector    = KERNEL_CS;
    idt[index].ist         = ist;
    idt[index].type_attr   = type_attr;
    idt[index].offset_mid  = (u16)((handler >> 16) & 0xFFFFu);
    idt[index].offset_high = (u32)(handler >> 32);
    idt[index].reserved    = 0;
}

void idt_init(void)
{
    kmemset(idt, 0, IDT_COUNT * sizeof(idt_entry_t));

    for (u32 i = 0; i < IDT_COUNT; i++)
        set_gate(i, (u64)(uintptr_t)isr_default, 0x8E, 0);

    for (u32 i = 0; i < 32; i++)
        set_gate(i, isr_stubs[i], 0x8E, 0);

    set_gate(SYSCALL_VECTOR, (u64)(uintptr_t)syscall_entry, 0xEE, 0);

    __asm__ volatile ("lidt %0" : : "m"(idtr));

    serial_printf("[INIT] IDT at 0x1000: 32 exceptions + syscall gate (DPL 3)\r\n");
}

void exception_handler(u64 *frame)
{
    u64 cr2;
    __asm__ volatile ("movq %%cr2, %0" : "=r"(cr2));

    u64 vector  = frame[0];
    u64 error   = frame[1];
    u64 rip     = frame[2];
    u64 cs      = frame[3];
    u64 eflags  = frame[4];
    int from_user = (cs & 3u) == 3u;

    panic_context_t ctx;
    kmemset(&ctx, 0, sizeof(ctx));
    ctx.vector    = vector;
    ctx.error     = error;
    ctx.eip       = rip;
    ctx.cs        = cs;
    ctx.eflags    = eflags;
    ctx.from_user = from_user;
    if (from_user) {
        ctx.esp = frame[5];
        ctx.ss  = frame[6];
    }
    ctx.cr2 = cr2;

    serial_printf("\r\n[EXCEPTION] vector %d from %s RIP=0x%x CS=0x%x CR2=0x%x\r\n",
                  (u32)vector, from_user ? "ring3" : "ring0",
                  (u32)rip, (u32)cs, (u32)cr2);

    panic_raise(from_user ? PANIC_USER_EXCEPTION : PANIC_KERNEL_EXCEPTION,
                from_user ? "user exception" : "kernel exception",
                (u32)vector, &ctx);
}
