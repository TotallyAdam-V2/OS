#ifndef OS_PAGING_H
#define OS_PAGING_H

#include "types.h"

void paging_init(void);

void paging_map_user(u64 addr, u64 size);

#endif
