

#include "panic.h"
#include "dev.h"
#include "config.h"
#include "vfs.h"
#include "elf.h"
#include "user.h"
#include "syscall.h"
#include "vga.h"
#include "serial.h"
#include "printf.h"
#include "regs.h"
#include "heap.h"
#include "timer.h"
#include "string.h"
#include "types.h"

#define VGA_COLS       80u
#define REASON_MAX     96u
#define RECOVERY_SIZE  16384u

static char panic_reason[REASON_MAX] = "unknown";
static u32  panic_info;
static panic_context_t panic_ctx;

static void center(u32 row, const char *text)
{
    u32 len = 0;
    while (text[len]) len++;
    u32 col = len < VGA_COLS ? (VGA_COLS - len) / 2 : 0;
    vga_gotoxy(row, col);
    vga_puts(text);
}

static void clear_line(u32 row)
{
    vga_gotoxy(row, 0);
    for (u32 col = 0; col < VGA_COLS; col++)
        vga_putc(' ');
}

static void put_hex(u32 value)
{
    static const char digits[] = "0123456789ABCDEF";
    vga_puts("0x");
    for (int shift = 28; shift >= 0; shift -= 4)
        vga_putc(digits[(value >> shift) & 0xFu]);
}

static void panic_screen(u32 code, u32 info)
{
    vga_set_attr(0x4F);
    vga_clear();

    center(7, "KERNEL PANIC");
    center(10, panic_reason);

    clear_line(12);
    center(12, "The kernel stopped safely. Recovery starting.");
    clear_line(14);
    vga_gotoxy(14, 0);
    vga_puts("code ");
    put_hex(code);
    vga_puts("   info ");
    put_hex(info);

    timer_delay_ms(900);
}

static void recovery_screen(u32 attempt)
{
    vga_init();
    vga_set_attr(0x1A);
    vga_clear();

    center(8, "KERNEL RECOVERY");
    center(11, "Restarting the userspace console...");

    vga_set_attr(0x1F);
    clear_line(14);
    vga_gotoxy(14, 0);
    vga_puts("attempt ");
    vga_putc((char)('0' + (attempt % 10)));
}

void panic_init(void)
{
    panic_recover_esp = KERNEL_STACK_TOP;
    panic_count = 0;
}

void panic_raise(u32 code, const char *reason, u32 info,
                 const panic_context_t *ctx)
{
    u32 i = 0;
    if (reason) {
        while (reason[i] && i + 1 < REASON_MAX) {
            panic_reason[i] = reason[i];
            i++;
        }
    }
    panic_reason[i] = 0;
    panic_info = info;

    if (ctx)
        kmemcpy(&panic_ctx, (const void *)ctx, sizeof(panic_ctx));
    else
        kmemset(&panic_ctx, 0, sizeof(panic_ctx));

    serial_printf("\r\n[PANIC] code=%d reason=%s info=0x%x\r\n",
                  code, panic_reason, info);
    if (ctx) {
        serial_printf("[PANIC] origin=%s vector=%d error=0x%x "
                      "RIP=0x%x CS=0x%x RFLAGS=0x%x RSP=0x%x SS=0x%x CR2=0x%x\r\n",
                      ctx->from_user ? "ring3" : "ring0", (u32)ctx->vector,
                      (u32)ctx->error, (u32)ctx->eip, (u32)ctx->cs,
                      (u32)ctx->eflags, (u32)ctx->esp, (u32)ctx->ss,
                      (u32)ctx->cr2);
    }
    dump_regs();

    panic_screen(code, info);
    panic(code);
}

u64 panic_recovery(u64 code)
{
    panic_count++;

    serial_printf("\r\n[RECOVERY] attempt %d after panic code %d\r\n",
                  (u32)panic_count, (u32)code);

    if (panic_count > PANIC_MAX_RECOVERIES) {
        serial_printf("[RECOVERY] limit reached - system halted\r\n");
        vga_init();
        vga_set_attr(0x4F);
        vga_clear();
        center(10, "RECOVERY FAILED");
        center(13, "The kernel is halted.");
        timer_delay_ms(1500);
        return 0;
    }

    recovery_screen((u32)panic_count);
    timer_delay_ms(1000);

    syscall_reset_shell();
    dev_reset_corruption();

    u8 *app = (u8 *)kmalloc(RECOVERY_SIZE);
    if (!app)
        panic_raise(PANIC_ELF, "recovery buffer alloc failed", 0, 0);

    int n = vfs_read_file("/bin/console.elf", app, RECOVERY_SIZE);
    u64 entry;
    if (n <= 0 || !elf_load(app, (u64)n, &entry)) {
        serial_printf("[RECOVERY] ERROR: could not reload console.elf\r\n");
        panic_raise(PANIC_ELF, "recovery console load failed", (u32)n, 0);
    }

    serial_printf("[RECOVERY] console reloaded at 0x%x; returning to Ring 3\r\n",
                  (u32)entry);
    vga_init();
    jump_to_user(entry, USER_STACK_TOP);
    return 0;
}
