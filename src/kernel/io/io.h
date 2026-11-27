#ifndef OS_IO_H
#define OS_IO_H

#include "types.h"

static inline void outb(u16 port, u8 value)
{
    __asm__ volatile ("outb %0, %1" : : "a"(value), "d"(port));
}

static inline u8 inb(u16 port)
{
    u8 result;
    __asm__ volatile ("inb %1, %0" : "=a"(result) : "d"(port));
    return result;
}

static inline u16 inw(u16 port)
{
    u16 result;
    __asm__ volatile ("inw %1, %0" : "=a"(result) : "d"(port));
    return result;
}

static inline void outw(u16 port, u16 value)
{
    __asm__ volatile ("outw %0, %1" : : "a"(value), "d"(port));
}

#endif
