

#include "string.h"
#include "types.h"

void kmemcpy(void *dst, const void *src, size_t n)
{
    u8 *d = (u8 *)dst;
    const u8 *s = (const u8 *)src;

    while (n--)
        *d++ = *s++;
}

void kmemset(void *dst, u8 value, size_t n)
{
    u8 *d = (u8 *)dst;

    while (n--)
        *d++ = value;
}
