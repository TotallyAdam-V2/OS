#ifndef OS_IDT_H
#define OS_IDT_H

#include "types.h"

void idt_init(void);

void exception_handler(u64 *frame);

#endif
