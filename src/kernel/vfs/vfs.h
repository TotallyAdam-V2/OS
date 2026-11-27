#ifndef OS_VFS_H
#define OS_VFS_H

#include "types.h"

#define VFS_MAX_FS   4u
#define VFS_MAX_MOUNT 4u
#define VFS_NAME_MAX 32u
#define VFS_PREFIX_MAX 32u

typedef struct {
    const char *name;
    int  (*init)(void);
    int  (*read_file)(const char *path, void *dst, u32 max);
    int  (*list)(const char *path, char *buf, u32 max);
    int  (*chdir)(const char *path);
    void (*getcwd)(char *buf, u32 max);
} vfs_ops_t;

int  vfs_register(const char *name, const vfs_ops_t *ops);
int  vfs_mount(const char *prefix, const char *name);

int  vfs_read_file(const char *path, void *dst, u32 max);
int  vfs_list(const char *path, char *buf, u32 max);
int  vfs_chdir(const char *path);
void vfs_getcwd(char *buf, u32 max);

void dev_vfs_corrupt(void);
void dev_vfs_restore(void);

#endif
