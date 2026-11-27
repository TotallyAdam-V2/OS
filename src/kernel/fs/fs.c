

#include "fs.h"
#include "vfs.h"
#include "fat.h"
#include "printf.h"

int fs_init(void)
{
    if (!vfs_register("fat32", &fat_ops)) {
        serial_printf("[FS] ERROR: fat32 backend could not be registered\r\n");
        return 0;
    }
    if (!vfs_mount("/", "fat32")) {
        serial_printf("[FS] ERROR: could not mount fat32 at /\r\n");
        return 0;
    }

    serial_printf("[FS] root filesystem mounted through VFS\r\n");
    return 1;
}
