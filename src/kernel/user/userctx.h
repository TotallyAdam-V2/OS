#ifndef OS_USERCTX_H
#define OS_USERCTX_H

#include "types.h"

typedef struct {
    u64 rax, rdi, rsi, rdx;
    u64 r10, r8, r9, rbx, rbp;
    u64 r12, r13, r14, r15;
    u64 rip, cs, rflags, rsp, ss;
} user_ctx_t;

void restore_user_context(user_ctx_t *ctx);

#endif
