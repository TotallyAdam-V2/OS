

#include "ata.h"
#include "io.h"
#include "types.h"

#define ATA_DATA   0x1F0u
#define ATA_COUNT  0x1F2u
#define ATA_LBA_LO 0x1F3u
#define ATA_LBA_MD 0x1F4u
#define ATA_LBA_HI 0x1F5u
#define ATA_DRIVE  0x1F6u
#define ATA_STATUS 0x1F7u
#define ATA_CMD    0x1F7u

static int ata_wait_ready(int require_drq)
{
    u32 guard = 0x200000;

    while (--guard) {
        u8 st = inb(ATA_STATUS);
        if (st & 0x01) return 0;
        if (require_drq) {
            if (st & 0x08) return 1;
        } else {
            if ((st & 0xC0) == 0x40) return 1;
        }
    }
    return 0;
}

int ata_read_sectors(u32 lba, u32 count, void *dst)
{
    u16 *out = (u16 *)dst;

    if (count == 0 || count > 255 || lba > 0x0FFFFFFFu)
        return 0;
    if (!ata_wait_ready(0))
        return 0;

    outb(ATA_DRIVE, (u8)(0xE0u | ((lba >> 24) & 0x0Fu)));
    outb(ATA_COUNT, (u8)count);
    outb(ATA_LBA_LO, (u8)(lba & 0xFFu));
    outb(ATA_LBA_MD, (u8)((lba >> 8) & 0xFFu));
    outb(ATA_LBA_HI, (u8)((lba >> 16) & 0xFFu));
    outb(ATA_CMD, 0x20u);

    for (u32 s = 0; s < count; s++) {
        if (!ata_wait_ready(1))
            return 0;
        for (u32 i = 0; i < 256; i++)
            *out++ = inw(ATA_DATA);
    }
    return 1;
}
