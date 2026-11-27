#ifndef OS_FAT_H
#define OS_FAT_H

#include "types.h"
#include "vfs.h"

typedef struct {
    char name[12];
    u8  attr;
    u32 cluster;
    u32 size;
} fat_entry_t;

extern const vfs_ops_t fat_ops;

int fat_resolve(const char *path, fat_entry_t *out);

int fat_read_file(const char *path, void *dst, u32 max);

int fat_list_into(const char *path, char *buf, u32 max);

int  fat_chdir(const char *path);
void fat_getcwd(char *buf, u32 max);

void dev_fat_corrupt(void);
void dev_fat_restore(void);

#endif
