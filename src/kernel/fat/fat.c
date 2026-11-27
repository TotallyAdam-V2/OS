

#include "fat.h"
#include "ata.h"
#include "config.h"
#include "heap.h"
#include "printf.h"
#include "serial.h"
#include "string.h"
#include "types.h"

#define EOC_MIN 0x0FFFFFF8u

typedef struct {
    u8 raw[32];
    char name[12];
    u8  attr;
    u32 cluster;
    u32 size;
} raw_entry_t;

static u8  bpb[512];
static u32 bytes_per_sector;
static u32 sectors_per_cluster;
static u32 reserved_sectors;
static u32 fat_count;
static u32 fat_sectors;
static u32 data_lba;
static u32 root_cluster;
static u8 *fat_table;
static u32 cluster_bytes;
static u8  cluster_buf[4096];

static u32 cwd_cluster = FS_ROOT_CLUSTER;
static char cwd_path[128] = "/user";

static u16 le16(const u8 *p) { return (u16)(p[0] | (p[1] << 8)); }
static u32 le32(const u8 *p)
{
    return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}

static int mem_eq(const char *a, const char *b, u32 n)
{
    for (u32 i = 0; i < n; i++)
        if (a[i] != b[i]) return 0;
    return 1;
}

static char upper(char c)
{
    return (c >= 'a' && c <= 'z') ? (char)(c - 32) : c;
}

static void to83(const char *s, char out[11])
{
    kmemset(out, ' ', 11);

    if (s[0] == '.' && s[1] == 0) { out[0] = '.'; return; }
    if (s[0] == '.' && s[1] == '.' && s[2] == 0) { out[0] = out[1] = '.'; return; }

    int i = 0;
    while (*s && *s != '.' && i < 8) out[i++] = upper(*s++);
    if (*s == '.') {
        s++;
        int j = 0;
        while (*s && j < 3) out[8 + j++] = upper(*s++);
    }
}

static u32 fat_next(u32 c)
{
    if (c < 2 || c >= EOC_MIN) return EOC_MIN;
    return le32(fat_table + c * 4) & 0x0FFFFFFFu;
}

static int read_cluster(u32 c)
{
    if (c < 2 || c >= EOC_MIN) return 0;
    u32 lba = data_lba + (c - 2) * sectors_per_cluster;
    return ata_read_sectors(lba, sectors_per_cluster, cluster_buf);
}

static int dir_next(u32 *cluster, u32 *index, raw_entry_t *out)
{
    while (*cluster >= 2 && *cluster < EOC_MIN) {
        u32 sector_off = (*index * 32) / bytes_per_sector;
        u32 entry_off  = (*index * 32) % bytes_per_sector;

        if (sector_off >= sectors_per_cluster) {
            *cluster = fat_next(*cluster);
            *index = 0;
            continue;
        }
        if (*index == 0 && !read_cluster(*cluster))
            return 0;
        if (sector_off != 0 && !read_cluster(*cluster))
            return 0;

        kmemcpy(out->raw, cluster_buf + sector_off * bytes_per_sector + entry_off, 32);
        (*index)++;

        if (out->raw[0] == 0x00) return 0;
        if (out->raw[0] == 0xE5 || out->raw[11] == 0x0F) continue;

        kmemcpy(out->name, out->raw, 11);
        out->name[11] = 0;
        out->attr = out->raw[11];
        out->cluster = ((u32)le16(out->raw + 20) << 16) | le16(out->raw + 26);
        out->size = le32(out->raw + 28);
        return 1;
    }
    return 0;
}

static int find_in_dir(u32 dir_cluster, const char *name, raw_entry_t *out)
{
    char want[11];
    to83(name, want);

    u32 c = dir_cluster, i = 0;
    raw_entry_t e;
    while (dir_next(&c, &i, &e)) {
        if (mem_eq(e.name, want, 11)) {
            kmemcpy(out, &e, sizeof(raw_entry_t));
            return 1;
        }
    }
    return 0;
}

static void raw_to_public(const raw_entry_t *e, fat_entry_t *out)
{
    kmemcpy(out->name, e->name, 11);
    out->name[11] = 0;
    out->attr = e->attr;
    out->cluster = e->cluster;
    out->size = e->size;
}

static u32 parent_of(u32 dir_cluster)
{
    raw_entry_t e;
    if (find_in_dir(dir_cluster, "..", &e))
        return e.cluster;
    return root_cluster;
}

static int fat_mount(void)
{
    if (!ata_read_sectors(FS_START_LBA, 1, bpb) ||
        bpb[510] != 0x55 || bpb[511] != 0xAA) {
        serial_printf("[FAT32] ERROR: no volume at LBA %d\r\n", FS_START_LBA);
        return 0;
    }

    bytes_per_sector   = le16(bpb + 11);
    sectors_per_cluster = bpb[13];
    reserved_sectors   = le16(bpb + 14);
    fat_count          = bpb[16];
    fat_sectors        = le32(bpb + 36);
    if (fat_sectors == 0) fat_sectors = le16(bpb + 22);
    root_cluster       = le32(bpb + 44);
    data_lba           = FS_START_LBA + reserved_sectors + fat_count * fat_sectors;
    cluster_bytes      = bytes_per_sector * sectors_per_cluster;

    fat_table = (u8 *)kmalloc(fat_sectors * bytes_per_sector);
    if (!fat_table || !ata_read_sectors(FS_START_LBA + reserved_sectors,
                                        fat_sectors, fat_table)) {
        serial_printf("[FAT32] ERROR: could not read FAT\r\n");
        return 0;
    }

    fat_entry_t user;
    if (fat_resolve("/user", &user)) {
        cwd_cluster = user.cluster;
        kmemcpy(cwd_path, "/user", 6);
    }

    serial_printf("[FAT32] mounted at LBA %d: %d bytes/sec, %d sec/cluster, "
                  "root=%d, FAT=%d sec\r\n",
                  FS_START_LBA, bytes_per_sector, sectors_per_cluster,
                  root_cluster, fat_sectors);
    serial_printf("[FAT32] cwd = %s (cluster %d)\r\n", cwd_path, cwd_cluster);
    return 1;
}

static int split_next(const char **p, char *comp, u32 max)
{
    while (**p == '/') (*p)++;
    if (**p == 0) return 0;

    u32 i = 0;
    while (**p && **p != '/' && i + 1 < max)
        comp[i++] = *(*p)++;
    comp[i] = 0;
    return 1;
}

int fat_resolve(const char *path, fat_entry_t *out)
{
    const char *p = path;
    u32 cur = (path[0] == '/') ? root_cluster : cwd_cluster;
    raw_entry_t e;
    char comp[64];
    int found = 0;

    while (split_next(&p, comp, sizeof(comp))) {
        if (mem_eq(comp, ".", 2)) continue;

        if (mem_eq(comp, "..", 3)) {
            cur = parent_of(cur);
            found = 1;
            continue;
        }
        if (!find_in_dir(cur, comp, &e))
            return 0;
        cur = e.cluster;
        raw_to_public(&e, out);
        found = 1;
    }

    if (!found) {
        kmemset(out->name, 0, 12);
        out->name[0] = '/';
        out->attr = 0x10;
        out->cluster = cur;
        out->size = 0;
    }
    return 1;
}

int fat_read_file(const char *path, void *dst, u32 max)
{
    fat_entry_t f;
    if (!fat_resolve(path, &f) || (f.attr & 0x10)) return 0;

    u32 limit = f.size < max ? f.size : max;
    u32 off = 0, c = f.cluster;
    while (c >= 2 && c < EOC_MIN && off < limit) {
        if (!read_cluster(c)) break;
        u32 chunk = cluster_bytes;
        if (chunk > limit - off) chunk = limit - off;
        kmemcpy((u8 *)dst + off, cluster_buf, chunk);
        off += chunk;
        c = fat_next(c);
    }
    return (int)off;
}

static void app_str(char *buf, u32 *pos, u32 max, const char *s)
{
    while (*s && *pos + 1 < max) buf[(*pos)++] = *s++;
}

static int blank_name(const char *name)
{
    for (u32 i = 0; i < 11; i++)
        if (name[i] != ' ') return 0;
    return 1;
}

static void app_name(char *buf, u32 *pos, u32 max, const char *name)
{
    char tmp[13];
    u32 n = 0;

    for (u32 i = 0; i < 8 && name[i] != ' '; i++)
        tmp[n++] = name[i];

    int dotted = 0;
    for (u32 i = 8; i < 11 && name[i] != ' '; i++) {
        if (!dotted) { tmp[n++] = '.'; dotted = 1; }
        tmp[n++] = name[i];
    }

    for (u32 i = 0; i < n && *pos + 1 < max; i++)
        buf[(*pos)++] = tmp[i];
}

static void app_dec(char *buf, u32 *pos, u32 max, u32 v)
{
    char tmp[12];
    int n = 0;
    if (!v) tmp[n++] = '0';
    while (v) { tmp[n++] = (char)('0' + v % 10); v /= 10; }
    while (n && *pos + 1 < max) buf[(*pos)++] = tmp[--n];
}

int fat_list_into(const char *path, char *buf, u32 max)
{
    fat_entry_t dir;
    if (!fat_resolve(path ? path : cwd_path, &dir) || !(dir.attr & 0x10))
        return 0;

    u32 pos = 0, line = 0, c = dir.cluster, i = 0;
    raw_entry_t e;
    while (dir_next(&c, &i, &e)) {
        if (blank_name(e.name) ||
            mem_eq(e.name, ".          ", 11) ||
            mem_eq(e.name, "..         ", 11))
            continue;

        app_name(buf, &pos, max, e.name);
        if (e.attr & 0x10) {
            app_str(buf, &pos, max, "/    <DIR>\n");
        } else {
            while (pos - line < 16 && pos + 1 < max) buf[pos++] = ' ';
            app_dec(buf, &pos, max, e.size);
            app_str(buf, &pos, max, "\n");
        }
        line = pos;
    }
    buf[pos < max ? pos : max - 1] = 0;
    return (int)pos;
}

int fat_chdir(const char *path)
{
    fat_entry_t e;
    if (!fat_resolve(path, &e) || !(e.attr & 0x10)) return 0;

    cwd_cluster = e.cluster;
    if (path[0] == '/') {
        u32 i = 0;
        while (path[i] && i + 1 < sizeof(cwd_path)) { cwd_path[i] = path[i]; i++; }
        cwd_path[i] = 0;
    } else {
        u32 n = 0;
        while (cwd_path[n] && n + 1 < sizeof(cwd_path)) n++;
        if (n > 1) cwd_path[n++] = '/';
        u32 i = 0;
        while (path[i] && n + 1 < sizeof(cwd_path)) cwd_path[n++] = path[i++];
        cwd_path[n] = 0;
    }
    return 1;
}

void fat_getcwd(char *buf, u32 max)
{
    u32 i = 0;
    while (cwd_path[i] && i + 1 < max) { buf[i] = cwd_path[i]; i++; }
    buf[i] = 0;
}

static int fat_vfs_read(const char *path, void *dst, u32 max)
{
    return fat_read_file(path, dst, max);
}

static int fat_vfs_list(const char *path, char *buf, u32 max)
{
    return fat_list_into(path, buf, max);
}

static int fat_vfs_chdir(const char *path)
{
    return fat_chdir(path);
}

static void fat_vfs_getcwd(char *buf, u32 max)
{
    fat_getcwd(buf, max);
}

const vfs_ops_t fat_ops = {
    "fat32",
    fat_mount,
    fat_vfs_read,
    fat_vfs_list,
    fat_vfs_chdir,
    fat_vfs_getcwd
};

#define DEV_FAT_BYTES 2048u

static u8  fat_backup[DEV_FAT_BYTES];
static u8  bpb_backup[512];
static u32 cwd_cluster_backup;
static char cwd_path_backup[128];
static u32 dev_fat_len;
static int dev_fat_corrupted;

void dev_fat_corrupt(void)
{
    dev_fat_len = fat_sectors * bytes_per_sector;
    if (dev_fat_len > DEV_FAT_BYTES) dev_fat_len = DEV_FAT_BYTES;

    if (fat_table && dev_fat_len) {
        kmemcpy(fat_backup, fat_table, dev_fat_len);
        kmemset(fat_table, 0xA5, dev_fat_len);
    }

    kmemcpy(bpb_backup, bpb, sizeof(bpb));
    kmemset(bpb, 0x5A, sizeof(bpb));

    cwd_cluster_backup = cwd_cluster;
    kmemcpy(cwd_path_backup, cwd_path, sizeof(cwd_path));
    cwd_cluster = 0;
    kmemset(cwd_path, 'X', sizeof(cwd_path) - 1);
    cwd_path[sizeof(cwd_path) - 1] = 0;

    dev_fat_corrupted = 1;
}

void dev_fat_restore(void)
{
    if (!dev_fat_corrupted) return;

    if (fat_table && dev_fat_len)
        kmemcpy(fat_table, fat_backup, dev_fat_len);
    kmemcpy(bpb, bpb_backup, sizeof(bpb));

    cwd_cluster = cwd_cluster_backup;
    kmemcpy(cwd_path, cwd_path_backup, sizeof(cwd_path));

    dev_fat_corrupted = 0;
}
