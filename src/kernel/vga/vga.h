#ifndef OS_VGA_H
#define OS_VGA_H

#include "types.h"

void vga_init(void);
void vga_use_text_mode(void);
void vga_clear(void);
void vga_set_attr(u8 attr);
void vga_gotoxy(u32 row, u32 col);
void vga_putc(char c);
void vga_puts(const char *s);

#endif
