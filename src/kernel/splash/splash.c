

#include "splash.h"
#include "timer.h"
#include "vga.h"
#include "types.h"

#define VGA_COLS      80u
#define STATUS_ROW    14u
#define PROGRESS_ROW  17u

#define SPLASH_TICKS  200u

static u32 str_len(const char *s)
{
    u32 n = 0;
    while (s[n]) n++;
    return n;
}

static void center(u32 row, const char *text)
{
    u32 len = str_len(text);
    u32 col = len < VGA_COLS ? (VGA_COLS - len) / 2 : 0;
    vga_gotoxy(row, col);
    vga_puts(text);
}

static void clear_line(u32 row)
{
    vga_gotoxy(row, 0);
    for (u32 col = 0; col < VGA_COLS; col++)
        vga_putc(' ');
}

static void put_dec(u32 value)
{
    char digits[8];
    u32 n = 0;

    if (value == 0) {
        vga_putc('0');
        return;
    }
    while (value) {
        digits[n++] = (char)('0' + (value % 10));
        value /= 10;
    }
    while (n)
        vga_putc(digits[--n]);
}

static void draw_progress(u32 percent)
{
    vga_set_attr(0x1F);
    clear_line(PROGRESS_ROW);
    vga_gotoxy(PROGRESS_ROW, 0);
    vga_puts("Loading [");

    u32 filled = percent * 32u / 100u;
    for (u32 i = 0; i < 32u; i++)
        vga_putc(i < filled ? '#' : '.');

    vga_puts("] ");
    put_dec(percent);
    vga_putc('%');
}

void splash_begin(void)
{
    vga_set_attr(0x1F);
    vga_clear();

    vga_set_attr(0x1A);
    vga_gotoxy(3, 0);
    for (u32 col = 0; col < VGA_COLS; col++)
        vga_putc('=');
    vga_gotoxy(20, 0);
    for (u32 col = 0; col < VGA_COLS; col++)
        vga_putc('=');

    vga_set_attr(0x1E);
    center(6, "OS");
    vga_set_attr(0x1F);
    center(8, "64-bit bare-metal system");
    center(9, "Boot splash - loading kernel modules");

    vga_set_attr(0x1B);
    center(22, "Hello World! - VGA text ready");

    splash_status("Booting");
    draw_progress(0);
}

void splash_status(const char *text)
{
    vga_set_attr(0x1F);
    clear_line(STATUS_ROW);
    vga_gotoxy(STATUS_ROW, 0);
    vga_puts("Status: ");
    vga_puts(text);
}

void splash_finish(void)
{
    for (u32 tick = 1; tick <= SPLASH_TICKS; tick++) {
        timer_delay_ms(10);
        draw_progress(tick * 100u / SPLASH_TICKS);
        if (tick == SPLASH_TICKS)
            splash_status("Ready - starting console");
    }

    vga_set_attr(0x0F);
    vga_clear();
}
