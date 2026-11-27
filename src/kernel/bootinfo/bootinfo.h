#ifndef OS_BOOTINFO_H
#define OS_BOOTINFO_H

#include "types.h"

#define BOOT_INFO_ADDR 0x9000u
#define BOOT_INFO_MAGIC 0x46424F4Fu

typedef struct {
    u64 fb_ptr;
    u32 fb_pitch;
    u16 fb_width;
    u16 fb_height;
    u16 fb_bpp;
    u16 reserved;
    u32 magic;
} boot_info_t;

#endif
