

#include "vfs.h"
#include "string.h"
#include "types.h"

typedef struct {
    char name[VFS_NAME_MAX];
    const vfs_ops_t *ops;
} vfs_fs_t;

typedef struct {
    char prefix[VFS_PREFIX_MAX];
    u32 fs;
} vfs_mount_t;

static vfs_fs_t fs_table[VFS_MAX_FS];
static vfs_mount_t mounts[VFS_MAX_MOUNT];
static u32 fs_count;
static u32 mount_count;
static int current_mount = -1;

static int name_eq(const char *a, const char *b)
{
    u32 i = 0;
    while (a[i] && b[i]) {
        if (a[i] != b[i]) return 0;
        i++;
    }
    return a[i] == 0 && b[i] == 0;
}

static u32 name_len(const char *s)
{
    u32 n = 0;
    while (s[n]) n++;
    return n;
}

static void copy_name(char *dst, const char *src, u32 max)
{
    u32 i = 0;
    while (src[i] && i + 1 < max) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = 0;
}

static int find_fs(const char *name)
{
    for (u32 i = 0; i < fs_count; i++)
        if (name_eq(fs_table[i].name, name)) return (int)i;
    return -1;
}

int vfs_register(const char *name, const vfs_ops_t *ops)
{
    if (!name || !ops || !ops->init || !ops->read_file || !ops->list ||
        !ops->chdir || !ops->getcwd)
        return 0;
    if (find_fs(name) >= 0 || fs_count >= VFS_MAX_FS)
        return 0;
    if (!ops->init())
        return 0;

    copy_name(fs_table[fs_count].name, name, VFS_NAME_MAX);
    fs_table[fs_count].ops = ops;
    fs_count++;
    return 1;
}

int vfs_mount(const char *prefix, const char *name)
{
    int fs = find_fs(name);
    if (!prefix || fs < 0 || mount_count >= VFS_MAX_MOUNT)
        return 0;

    for (u32 i = 0; i < mount_count; i++)
        if (name_eq(mounts[i].prefix, prefix)) return 0;

    copy_name(mounts[mount_count].prefix, prefix, VFS_PREFIX_MAX);
    mounts[mount_count].fs = (u32)fs;
    current_mount = (int)mount_count;
    mount_count++;
    return 1;
}

static int prefix_matches(const char *path, const char *prefix)
{
    u32 i = 0;
    while (prefix[i]) {
        if (!path[i] || path[i] != prefix[i]) return 0;
        i++;
    }
    return path[i] == 0 || path[i] == '/';
}

static int mount_for(const char *path)
{

    if (!path || path[0] != '/') return current_mount;

    int best = -1;
    u32 best_len = 0;
    for (u32 i = 0; i < mount_count; i++) {
        const char *prefix = mounts[i].prefix;

        if (prefix[0] == '/' && prefix[1] == 0) {
            if (best < 0) best = (int)i;
            continue;
        }
        if (prefix_matches(path, prefix)) {
            u32 len = name_len(prefix);
            if (len > best_len) {
                best = (int)i;
                best_len = len;
            }
        }
    }
    return best;
}

static const vfs_ops_t *ops_for(const char *path)
{
    int m = mount_for(path);
    if (m < 0) return 0;
    return fs_table[mounts[m].fs].ops;
}

int vfs_read_file(const char *path, void *dst, u32 max)
{
    const vfs_ops_t *ops = ops_for(path);
    if (!ops || !path) return 0;
    return ops->read_file(path, dst, max);
}

int vfs_list(const char *path, char *buf, u32 max)
{
    const vfs_ops_t *ops = ops_for(path);
    if (!ops) return 0;
    return ops->list(path, buf, max);
}

int vfs_chdir(const char *path)
{
    if (!path) return 0;
    int m = mount_for(path);
    if (m < 0) return 0;
    if (!fs_table[mounts[m].fs].ops->chdir(path)) return 0;
    current_mount = m;
    return 1;
}

void vfs_getcwd(char *buf, u32 max)
{
    if (current_mount < 0) {
        if (max) buf[0] = 0;
        return;
    }
    fs_table[mounts[current_mount].fs].ops->getcwd(buf, max);
}

static char vfs_prefix_backup[VFS_MAX_MOUNT][VFS_PREFIX_MAX];
static char vfs_fsname_backup[VFS_MAX_FS][VFS_NAME_MAX];
static u32  vfs_fsindex_backup[VFS_MAX_MOUNT];
static u32  vfs_fs_count_backup;
static u32  vfs_mount_count_backup;
static int  vfs_current_backup;
static int  vfs_corrupted;

void dev_vfs_corrupt(void)
{
    for (u32 i = 0; i < VFS_MAX_MOUNT; i++) {
        kmemcpy(vfs_prefix_backup[i], mounts[i].prefix, VFS_PREFIX_MAX);
        vfs_fsindex_backup[i] = mounts[i].fs;
    }
    for (u32 i = 0; i < VFS_MAX_FS; i++)
        kmemcpy(vfs_fsname_backup[i], fs_table[i].name, VFS_NAME_MAX);

    vfs_fs_count_backup = fs_count;
    vfs_mount_count_backup = mount_count;
    vfs_current_backup = current_mount;

    for (u32 i = 0; i < VFS_MAX_MOUNT; i++) {
        kmemset(mounts[i].prefix, 'X', VFS_PREFIX_MAX - 1);
        mounts[i].prefix[VFS_PREFIX_MAX - 1] = 0;
        mounts[i].fs = 0xFFFFFFFFu;
    }
    for (u32 i = 0; i < VFS_MAX_FS; i++) {
        kmemset(fs_table[i].name, 'X', VFS_NAME_MAX - 1);
        fs_table[i].name[VFS_NAME_MAX - 1] = 0;
    }

    fs_count = 0;
    mount_count = 0;
    current_mount = -1;

    vfs_corrupted = 1;
}

void dev_vfs_restore(void)
{
    if (!vfs_corrupted) return;

    for (u32 i = 0; i < VFS_MAX_MOUNT; i++) {
        kmemcpy(mounts[i].prefix, vfs_prefix_backup[i], VFS_PREFIX_MAX);
        mounts[i].fs = vfs_fsindex_backup[i];
    }
    for (u32 i = 0; i < VFS_MAX_FS; i++)
        kmemcpy(fs_table[i].name, vfs_fsname_backup[i], VFS_NAME_MAX);

    fs_count = vfs_fs_count_backup;
    mount_count = vfs_mount_count_backup;
    current_mount = vfs_current_backup;
    vfs_corrupted = 0;
}
