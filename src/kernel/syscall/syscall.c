

#include "syscall.h"
#include "config.h"
#include "emergency.h"
#include "heap.h"
#include "elf.h"
#include "vfs.h"
#include "dev.h"
#include "kb.h"
#include "module.h"
#include "panic.h"
#include "printf.h"
#include "serial.h"
#include "string.h"
#include "types.h"
#include "user.h"
#include "userctx.h"
#include "vga.h"

#define SYS_WRITE     0u
#define SYS_EXIT      1u
#define SYS_CHDIR     2u
#define SYS_GETCWD    3u
#define SYS_LIST      4u
#define SYS_READ_FILE 5u
#define SYS_EXEC      6u
#define SYS_RUN_BIN   7u
#define SYS_GETC      8u
#define SYS_CLEAR     9u
#define SYS_PANIC     10u
#define SYS_MEM_CORRUPT 11u
#define SYS_MEM_HALF_DELETE 12u
#define SYS_EMERGENCY_VGA   13u

#define FILE_BUF_SIZE 16384u

static u8 *file_buf;
static user_ctx_t shell_ctx;
static int shell_saved = 0;

void syscall_reset_shell(void)
{
    shell_saved = 0;
}

static void save_shell_context(const syscall_frame_t *f)
{
    kmemset(&shell_ctx, 0, sizeof(shell_ctx));

    shell_ctx.rax = f->rax;
    shell_ctx.rdi = f->rdi;
    shell_ctx.rsi = f->rsi;
    shell_ctx.rdx = f->rdx;
    shell_ctx.r10 = f->r10;
    shell_ctx.r8  = f->r8;
    shell_ctx.r9  = f->r9;
    shell_ctx.rbx = f->rbx;
    shell_ctx.rbp = f->rbp;
    shell_ctx.r12 = f->r12;
    shell_ctx.r13 = f->r13;
    shell_ctx.r14 = f->r14;
    shell_ctx.r15 = f->r15;

    shell_ctx.rip    = f->rip;
    shell_ctx.cs     = USER_CS;
    shell_ctx.rflags = f->rflags;
    shell_ctx.rsp    = f->rsp;
    shell_ctx.ss     = USER_DS;

    shell_saved = 1;
}

u64 syscall_dispatch(syscall_frame_t *frame)
{
    if (!file_buf) {
        file_buf = (u8 *)kmalloc(FILE_BUF_SIZE);
        if (!file_buf) return (u64)-1;
    }

    switch (frame->rax) {
    case SYS_WRITE: {
        const char *s = (const char *)(uintptr_t)frame->rdi;
        for (u64 i = 0; i < frame->rsi; i++) {
            vga_putc(s[i]);
            serial_putc(s[i]);
        }
        return frame->rsi;
    }

    case SYS_EXIT:
        if (shell_saved) {
            shell_saved = 0;
            restore_user_context(&shell_ctx);
        }
        vga_puts("\n[OS] all userspace work finished\n");
        serial_printf("[USER] all userspace work finished\r\n");
        for (;;)
            __asm__ volatile ("hlt");

    case SYS_CHDIR:
        return vfs_chdir((const char *)(uintptr_t)frame->rdi) ? 0 : (u64)-1;

    case SYS_GETCWD:
        vfs_getcwd((char *)(uintptr_t)frame->rdi, (u32)frame->rsi);
        return 0;

    case SYS_LIST: {
        const char *path = frame->rdi ? (const char *)(uintptr_t)frame->rdi : 0;
        return (u64)vfs_list(path, (char *)(uintptr_t)frame->rsi, (u32)frame->rdx);
    }

    case SYS_READ_FILE: {
        return (u64)vfs_read_file((const char *)(uintptr_t)frame->rdi,
                                  (void *)(uintptr_t)frame->rsi, (u32)frame->rdx);
    }

    case SYS_EXEC: {
        const char *path = (const char *)(uintptr_t)frame->rdi;
        int n = vfs_read_file(path, file_buf, FILE_BUF_SIZE);
        u64 entry;
        if (n <= 0 || !elf_load(file_buf, (u64)n, &entry))
            return (u64)-1;

        save_shell_context(frame);
        shell_ctx.rax = 0;
        serial_printf("[EXEC] %s -> entry 0x%x (stack 0x%x)\r\n",
                      path, (u32)entry, (u32)APP_STACK_TOP);
        jump_to_user(entry, APP_STACK_TOP);
    }

    case SYS_RUN_BIN: {
        const char *path = (const char *)(uintptr_t)frame->rdi;
        int n = vfs_read_file(path, file_buf, FILE_BUF_SIZE);
        if (n <= 0) return (u64)-1;
        serial_printf("[BIN] running kernel-space module %s\r\n", path);
        return module_run(file_buf, (u64)n) ? 0 : (u64)-1;
    }

    case SYS_GETC:
        return (u64)(u8)kb_getc();

    case SYS_CLEAR:
        vga_init();
        return 0;

    case SYS_PANIC:
        panic_raise(PANIC_TEST, "userspace panic test", 0, 0);

    case SYS_MEM_CORRUPT:
        return (u64)dev_memory_corrupt(frame->rdi != 0);

    case SYS_MEM_HALF_DELETE:
        return (u64)dev_memory_half_delete();

    case SYS_EMERGENCY_VGA:
        Emergency_VGA();
        return 0;
    }

    return (u64)-1;
}
