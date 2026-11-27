#ifndef OS_ATA_H
#define OS_ATA_H

#include "types.h"

int ata_read_sectors(u32 lba, u32 count, void *dst);

#endif
