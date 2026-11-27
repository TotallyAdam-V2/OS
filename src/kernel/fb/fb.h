#ifndef OS_FB_H
#define OS_FB_H

#include "types.h"

void fb_init(void);
void fb_disable(void);
void fb_clear(u32 bg);
void fb_set_color(u32 fg, u32 bg);
void fb_gotoxy(u32 col, u32 row);
void fb_putc(char c);
void fb_puts(const char *s);

#endif
