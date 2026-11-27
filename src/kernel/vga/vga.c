#include "vga.h"

#include "fb.h"
#include "io.h"
#include "types.h"

#define VGA_COLS 80u
#define VGA_ROWS 25u
#define VGA_TEXT_BASE 0xB8000u
#define VGA_CELL_BYTES 2u

static u32 vga_row;
static u32 vga_col;
static u8 vga_attr = 0x0Fu;
static int text_mode;

static volatile u8 *const text_buf = (volatile u8 *)(uintptr_t)VGA_TEXT_BASE;

static const u32 palette[16] = {
    0x00000000u, 0x000000AAu, 0x0000AA00u, 0x0000AAAAu,
    0x00AA0000u, 0x00AA00AAu, 0x00AA5500u, 0x00AAAAAAu,
    0x00555555u, 0x005555FFu, 0x0055FF55u, 0x0055FFFFu,
    0x00FF5555u, 0x00FF55FFu, 0x00FFFF55u, 0x00FFFFFFu
};

static void apply_attr(void)
{
    if (!text_mode)
        fb_set_color(palette[vga_attr & 0x0Fu], palette[(vga_attr >> 4) & 0x0Fu]);
}

static void text_set_cursor(void)
{
    u32 pos = vga_row * VGA_COLS + vga_col;

    outb(0x3D4u, 0x0Eu);
    outb(0x3D5u, (u8)((pos >> 8) & 0xFFu));
    outb(0x3D4u, 0x0Fu);
    outb(0x3D5u, (u8)(pos & 0xFFu));
}

static void text_scroll(void)
{
    u32 row_bytes = VGA_COLS * VGA_CELL_BYTES;
    for (u32 i = 0; i < (VGA_ROWS - 1u) * row_bytes; i++)
        text_buf[i] = text_buf[i + row_bytes];

    for (u32 i = (VGA_ROWS - 1u) * row_bytes; i < VGA_ROWS * row_bytes; i += VGA_CELL_BYTES) {
        text_buf[i] = (u8)' ';
        text_buf[i + 1u] = vga_attr;
    }

    vga_row = VGA_ROWS - 1u;
}

static void text_clear(u8 attr)
{
    for (u32 i = 0; i < VGA_ROWS * VGA_COLS * VGA_CELL_BYTES; i += VGA_CELL_BYTES) {
        text_buf[i] = (u8)' ';
        text_buf[i + 1u] = attr;
    }

    vga_row = 0;
    vga_col = 0;
    text_set_cursor();
}

static void text_putc(char c)
{
    u32 off = (vga_row * VGA_COLS + vga_col) * VGA_CELL_BYTES;

    if (c == '\n') {
        vga_col = 0;
        vga_row++;
    } else if (c == '\r') {
        vga_col = 0;
    } else if (c == '\b') {
        if (vga_col) vga_col--;
    } else {
        text_buf[off] = (u8)c;
        text_buf[off + 1u] = vga_attr;
        if (++vga_col >= VGA_COLS) {
            vga_col = 0;
            vga_row++;
        }
    }

    if (vga_row >= VGA_ROWS) text_scroll();
    text_set_cursor();
}

static void frame_putc(char c)
{
    if (c == '\n') {
        vga_col = 0;
        vga_row++;
    } else if (c == '\r') {
        vga_col = 0;
    } else if (c == '\b') {
        if (vga_col) vga_col--;
    } else {
        fb_putc(c);
        if (++vga_col >= VGA_COLS) {
            vga_col = 0;
            vga_row++;
        }
    }

    if (vga_row >= VGA_ROWS) {
        vga_row = VGA_ROWS - 1u;
        fb_gotoxy(0, VGA_ROWS - 1u);
    }
    fb_gotoxy(vga_col, vga_row);
}

void vga_use_text_mode(void)
{
    text_mode = 1;
    text_clear(vga_attr);
}

void vga_init(void)
{
    text_mode = 0;
    fb_init();
    vga_attr = 0x0Fu;
    apply_attr();
    vga_clear();
}

void vga_clear(void)
{
    if (text_mode) {
        text_clear(vga_attr);
        return;
    }

    apply_attr();
    fb_gotoxy(0, 0);
    fb_clear(palette[(vga_attr >> 4) & 0x0Fu]);
    vga_row = 0;
    vga_col = 0;
}

void vga_set_attr(u8 attr)
{
    vga_attr = attr;
    apply_attr();
}

void vga_gotoxy(u32 row, u32 col)
{
    vga_row = row < VGA_ROWS ? row : VGA_ROWS - 1u;
    vga_col = col < VGA_COLS ? col : VGA_COLS - 1u;

    if (text_mode) {
        text_set_cursor();
        return;
    }

    fb_gotoxy(vga_col, vga_row);
}

void vga_putc(char c)
{
    apply_attr();
    if (text_mode)
        text_putc(c);
    else
        frame_putc(c);
}

void vga_puts(const char *s)
{
    while (*s)
        vga_putc(*s++);
}
