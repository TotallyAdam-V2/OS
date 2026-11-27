

#include "elf.h"
#include "paging.h"
#include "string.h"
#include "types.h"

static u16 le16(const u8 *p) { return (u16)(p[0] | (p[1] << 8)); }
static u32 le32(const u8 *p)
{
    return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24);
}
static u64 le64(const u8 *p)
{
    return (u64)le32(p) | ((u64)le32(p + 4) << 32);
}

int elf_load(const u8 *data, u64 size, u64 *entry)
{
    if (!data || !entry || size < 64) return 0;
    if (data[0] != 0x7F || data[1] != 'E' || data[2] != 'L' || data[3] != 'F')
        return 0;
    if (data[4] != 2 || data[5] != 1)
        return 0;
    if (le16(data + 16) != 2 || le16(data + 18) != 62)
        return 0;

    u64 phoff = le64(data + 32);
    u16 phentsize = le16(data + 54);
    u16 phnum = le16(data + 56);
    if (phentsize < 56 || phoff > size ||
        (u64)phnum * phentsize > size - phoff)
        return 0;

    for (u16 i = 0; i < phnum; i++) {
        const u8 *ph = data + phoff + (u64)i * phentsize;
        if (le32(ph) != 1) continue;

        u64 off    = le64(ph + 8);
        u64 vaddr  = le64(ph + 16);
        u64 filesz = le64(ph + 32);
        u64 memsz  = le64(ph + 40);

        if (off > size || filesz > size - off || memsz < filesz)
            return 0;
        if (vaddr < 0x40000u || vaddr >= 0x62000u || memsz > 0x62000u - vaddr)
            return 0;

        paging_map_user(vaddr, memsz);
        kmemcpy((void *)(uintptr_t)vaddr, data + off, (size_t)filesz);
        if (memsz > filesz)
            kmemset((void *)(uintptr_t)(vaddr + filesz), 0, (size_t)(memsz - filesz));
    }

    *entry = le64(data + 24);
    if (*entry < 0x40000u || *entry >= 0x62000u)
        return 0;
    return 1;
}
