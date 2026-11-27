

#include "serial.h"
#include "io.h"
#include "kb.h"
#include "types.h"

#define COM1 0x3F8u

void serial_init(void)
{
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x80);
    outb(COM1 + 0, 0x0C);
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);
    outb(COM1 + 2, 0xC7);
    outb(COM1 + 4, 0x0B);
}

void serial_putc(char c)
{
    u32 guard = 200000;

    kb_poll();
    while ((inb(COM1 + 5) & 0x20) == 0 && --guard)
        kb_poll();
    outb(COM1 + 0, (u8)c);
    kb_poll();
}
