#ifndef OS_SYSCALL_H
#define OS_SYSCALL_H

#include "types.h"

typedef struct {
    u64 rax, rdi, rsi, rdx;
    u64 r10, r8, r9, rbx, rbp;
    u64 r12, r13, r14, r15;
    u64 rip, rflags, rsp;
} syscall_frame_t;

u64 syscall_dispatch(syscall_frame_t *frame);

void syscall_reset_shell(void);

#endif
