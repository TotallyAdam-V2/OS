#ifndef OS_ELF_H
#define OS_ELF_H

#include "types.h"

int elf_load(const u8 *data, u64 size, u64 *entry);

#endif
