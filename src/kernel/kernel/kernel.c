

#include "types.h"
#include "config.h"
#include "vga.h"
#include "splash.h"
#include "serial.h"
#include "printf.h"
#include "heap.h"
#include "string.h"
#include "regs.h"
#include "gdt.h"
#include "idt.h"
#include "paging.h"
#include "panic.h"
#include "fs.h"
#include "vfs.h"
#include "elf.h"
#include "user.h"

#define BOOT_APP_SIZE 16384u

void kernel_main(void)
{

    serial_init();

    vga_init();
    panic_init();
    splash_begin();

    serial_printf("\r\n[BOOT] OS 64-bit kernel reached\r\n");
    serial_printf("[BOOT] Long mode + identity-mapped 4-level paging active\r\n");
    dump_regs();

    gdt_init();
    syscall_msr_init();
    serial_printf("[INIT] GDT64 loaded: kernel 0x08/0x10, user 0x1B/0x23, TSS64 0x28\r\n");
    serial_printf("[INIT] syscall/sysret MSRs armed (STAR/LSTAR/SFMASK)\r\n");
    dump_regs();
    splash_status("GDT/TSS ready");

    idt_init();
    dump_regs();
    splash_status("IDT and syscalls ready");

    paging_init();
    serial_printf("[INIT] Paging on: PML4 0x200000, PDPT 0x201000, PD 0x202000\r\n");
    dump_regs();
    splash_status("Paging enabled");

    serial_printf("[INIT] Boot splash active on VESA 1024x768 framebuffer\r\n");
    serial_printf("[INIT] SSFN2 bitmap font rendered on framebuffer; cursor follows output\r\n");
    serial_printf("[VGA] 'Hello World!' drawn on framebuffer only (not serial)\r\n");

    heap_init();
    dump_regs();
    serial_printf("[MEM] Heap %08x - %08x (128 KiB, first-fit)\r\n",
                  (u32)heap_start_addr(), (u32)heap_end_addr());

    void *a = kmalloc(16);
    void *b = kmalloc(64);
    serial_printf("[MEM] kmalloc(16) -> %08x, kmalloc(64) -> %08x\r\n",
                  (u32)(uintptr_t)a, (u32)(uintptr_t)b);
    if (a) kmemcpy(a, "memory allocation works", 24);
    if (a) serial_printf("[MEM] Read back from block A: %s\r\n", (char *)a);
    kfree(a);
    kfree(b);
    serial_printf("[MEM] Blocks freed and coalesced\r\n");
    dump_regs();
    splash_status("Heap ready");

    u8 *boot_app = (u8 *)kmalloc(BOOT_APP_SIZE);
    if (!boot_app)
        panic_raise(PANIC_ELF, "console buffer alloc failed", 0, 0);

    if (!fs_init())
        panic_raise(PANIC_FILESYSTEM, "filesystem init failed", 0, 0);
    dump_regs();
    splash_status("Filesystem mounted");

    int n = vfs_read_file("/bin/console.elf", boot_app, BOOT_APP_SIZE);
    u64 entry;
    if (n <= 0 || !elf_load(boot_app, (u64)n, &entry))
        panic_raise(PANIC_ELF, "console load failed", (u32)n, 0);

    serial_printf("[EXEC] /bin/console.elf -> 0x%x, cwd=/user, stack=0x%x\r\n",
                  (u32)entry, (u32)USER_STACK_TOP);
    dump_regs();
    splash_status("Console loaded - starting");

    splash_finish();
    serial_printf("[BOOT] Boot splash held for 2000 ms; console starting\r\n");

    jump_to_user(entry, USER_STACK_TOP);

    for (;;)
        __asm__ volatile ("hlt");
}