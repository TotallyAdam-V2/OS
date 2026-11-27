#ifndef OS_PANIC_H
#define OS_PANIC_H

#include "types.h"

#define PANIC_KERNEL_EXCEPTION 1u
#define PANIC_USER_EXCEPTION   2u
#define PANIC_FILESYSTEM       3u
#define PANIC_ELF              4u
#define PANIC_TEST             5u
#define PANIC_MEMORY_CORRUPTION 6u

#define PANIC_MAX_RECOVERIES   3u

typedef struct {
    u64 vector;
    u64 error;
    u64 eip;
    u64 cs;
    u64 eflags;
    u64 esp;
    u64 ss;
    u64 cr2;
    int from_user;
} panic_context_t;

extern volatile u64 panic_code;
extern volatile u64 panic_recover_esp;
extern volatile u64 panic_count;

void panic(u32 code) __attribute__((noreturn));

void panic_init(void);
void panic_raise(u32 code, const char *reason, u32 info,
                 const panic_context_t *ctx) __attribute__((noreturn));

u64 panic_recovery(u64 code);

#endif
