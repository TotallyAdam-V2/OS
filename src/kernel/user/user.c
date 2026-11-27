

#include "user.h"
#include "types.h"

void jump_to_user(u64 entry, u64 stack_top)
{

    __asm__ volatile (
        "movw $0x23, %%ax\n"
        "movw %%ax, %%ds\n"
        "movw %%ax, %%es\n"
        "movw %%ax, %%fs\n"
        "movw %%ax, %%gs\n"
        "pushq $0x23\n"
        "pushq %%rsi\n"
        "pushq $0x2\n"
        "pushq $0x1B\n"
        "pushq %%rdi\n"
        "iretq\n"
        :
        : "D"(entry), "S"(stack_top)
        : "rax", "memory"
    );
}
