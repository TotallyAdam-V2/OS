#ifndef OS_REGS_H
#define OS_REGS_H

#include "types.h"

typedef struct {
    u64 rax, rbx, rcx, rdx, rsi, rdi, rbp, rsp, rflags;
    u64 cr0, cr2, cr3;
    u16 cs, ds, es, fs, gs, ss;
    u8  gdtr[10];
} regs_t;

void capture_regs(regs_t *out);
void dump_regs(void);

#endif
