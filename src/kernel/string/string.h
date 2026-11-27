#ifndef OS_STRING_H
#define OS_STRING_H

#include "types.h"

void kmemcpy(void *dst, const void *src, size_t n);
void kmemset(void *dst, u8 value, size_t n);

#endif
