#ifndef OS_HEAP_H
#define OS_HEAP_H

#include "types.h"

#define HEAP_SIZE (128u * 1024u)

void  heap_init(void);
void *kmalloc(size_t n);
void  kfree(void *ptr);

u64 heap_start_addr(void);
u64 heap_end_addr(void);

void dev_heap_corrupt(void);
void dev_heap_restore(void);

#endif
