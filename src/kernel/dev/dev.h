#ifndef OS_DEV_H
#define OS_DEV_H

#include "types.h"

int  dev_memory_corrupt(int panic_after);
void dev_reset_corruption(void);

int  dev_memory_half_delete(void);

#endif
