

#include "fb.h"
#include "bootinfo.h"
#include "ssfn.h"
#include "ssfn_font.h"
#include "types.h"

#define FB_CHAR_W 8u
#define FB_CHAR_H 16u

static ssfn_buf_t fb;
static const ssfn_font_t *font = (const ssfn_font_t *)ssfn_font_data;
static const u8 *font_end = (const u8 *)ssfn_font_data + sizeof(ssfn_font_data);
static int have_fb;
static u32 fb_bpp;
static int cursor_x, cursor_y, cursor_on;

static void draw_cursor(int on);

static void set_pixel(int x, int y, u32 color)
{
    if (!have_fb || x < 0 || y < 0 || x >= fb.w || y >= fb.h) return;
    u32 off = (u32)y * fb.p + (u32)x * fb_bpp / 8u;
    if (fb_bpp == 24u) {
        fb.ptr[off]      = (u8)color;
        fb.ptr[off + 1u] = (u8)(color >> 8);
        fb.ptr[off + 2u] = (u8)(color >> 16);
    } else {
        *(u32 *)(fb.ptr + off) = color;
    }
}

static void fill_row(int y, int from_x, int to_x, u32 color)
{
    for (int x = from_x; x < to_x; x++) set_pixel(x, y, color);
}

void fb_clear(u32 bg)
{
    if (!have_fb) return;
    for (int y = 0; y < fb.h; y++) fill_row(y, 0, fb.w, bg);
    cursor_on = 0;
    cursor_x = cursor_y = 0;
    fb.x = 0;
    fb.y = 0;
}

void fb_set_color(u32 fg, u32 bg)
{
    fb.fg = fg;
    fb.bg = bg;
}

void fb_gotoxy(u32 col, u32 row)
{
    if (have_fb && cursor_on) {
        draw_cursor(0);
        cursor_on = 0;
    }
    fb.x = (int)(col * FB_CHAR_W);
    fb.y = (int)(row * FB_CHAR_H);
    cursor_x = fb.x;
    cursor_y = fb.y;
}

static void scroll_if_needed(void)
{
    if (!have_fb) return;
    while (fb.y + (int)FB_CHAR_H > fb.h) {
        for (int y = FB_CHAR_H; y < fb.h; y++)
            for (int x = 0; x < fb.w; x++) {
                u32 off = (u32)y * fb.p + (u32)x * fb_bpp / 8u;
                u32 col = 0;
                if (fb_bpp == 24u)
                    col = ((u32)fb.ptr[off + 2u] << 16) |
                          ((u32)fb.ptr[off + 1u] << 8) | fb.ptr[off];
                else
                    col = *(u32 *)(fb.ptr + off);
                set_pixel(x, y - FB_CHAR_H, col);
            }
        int top = fb.h - FB_CHAR_H;
        for (int y = top; y < fb.h; y++) fill_row(y, 0, fb.w, fb.bg);
        fb.y -= FB_CHAR_H;
        cursor_y -= FB_CHAR_H;
    }
}

static const u8 *find_char(u32 unicode)
{
    const u8 *p = (const u8 *)font + font->characters_offs;
    u32 i = 0;

    for (; p < font_end && i < 0x110000u; i++) {
        if (p[0] == 0xFF) { i += 65535u; p++; continue; }
        if ((p[0] & 0xC0) == 0xC0) {
            i += (u32)(((p[0] & 0x3F) << 8) | p[1]); p += 2; continue;
        }
        if ((p[0] & 0xC0) == 0x80) {
            i += (u32)(p[0] & 0x3F); p++; continue;
        }
        if (i == unicode) return p;
        p += 6u + (u32)p[1] * ((p[0] & 0x40) ? 6u : 5u);
    }
    return 0;
}

static void draw_cursor(int on)
{
    if (!have_fb) return;
    for (int y = 15; y < 16; y++)
        for (int x = 0; x < (int)FB_CHAR_W; x++)
            set_pixel(cursor_x + x, cursor_y + y, on ? fb.fg : fb.bg);
    cursor_on = on;
}

static void draw_glyph(u32 unicode)
{
    const u8 *ch = find_char(unicode);
    if (!ch) return;

    u8 t = ch[0], n = ch[1];
    const u8 *ref = ch + 6u;

    for (u32 k = 0; k < n; k++) {
        if (ref[0] == 255 && ref[1] == 255) {
            ref += (t & 0x40) ? 6u : 5u;
            continue;
        }
        int dx = (int)ref[0], dy = (int)ref[1];
        u32 off;
        if (t & 0x40) {
            off = ((u32)ref[5] << 24) | ((u32)ref[4] << 16) |
                  ((u32)ref[3] << 8) | ref[2];
            ref += 6u;
        } else {
            off = ((u32)ref[4] << 16) | ((u32)ref[3] << 8) | ref[2];
            ref += 5u;
        }
        const u8 *frg = (const u8 *)font + off;
        if (frg >= font_end || frg + 2u >= font_end) continue;

        if ((frg[0] & 0xE0) == 0x80) {
            u32 w = ((u32)(frg[0] & 0x1F) + 1u) * 8u;
            u32 h = (u32)frg[1] + 1u;
            const u8 *bits = frg + 2u;
            for (u32 sy = 0; sy < h; sy++) {
                for (u32 sx = 0; sx < w; sx++) {
                    u32 bit_index = sy * w + sx;
                    u32 value = (bits[bit_index >> 3] &
                                 (1u << (bit_index & 7u))) ? fb.fg : fb.bg;
                    set_pixel(fb.x + dx + (int)sx, fb.y + dy + (int)sy, value);
                }
            }
        }
    }
    fb.x += (int)ch[4];
}

void fb_putc(char c)
{
    if (!have_fb) return;

    draw_cursor(0);
    cursor_on = 0;

    if (c == '\n') {
        fb.x = 0;
        fb.y += FB_CHAR_H;
        scroll_if_needed();
    } else if (c == '\r') {
        fb.x = 0;
    } else if (c == '\b') {
        if (fb.x >= (int)FB_CHAR_W) fb.x -= (int)FB_CHAR_W;
    } else {
        draw_glyph((u8)c);
        scroll_if_needed();
    }

    cursor_x = fb.x;
    cursor_y = fb.y;
    draw_cursor(1);
}

void fb_puts(const char *s)
{
    while (*s) fb_putc(*s++);
}

void fb_init(void)
{
    const boot_info_t *info = (const boot_info_t *)(uintptr_t)BOOT_INFO_ADDR;

    have_fb = 0;
    if (info->magic != BOOT_INFO_MAGIC || !info->fb_ptr ||
        (info->fb_bpp != 24u && info->fb_bpp != 32u)) {
        fb.ptr = 0;
        fb.w = 80;
        fb.h = 25;
        fb.p = 320;
        return;
    }

    fb.ptr = (u8 *)(uintptr_t)info->fb_ptr;
    fb.w = (int16_t)info->fb_width;
    fb.h = (int16_t)info->fb_height;
    fb.p = (u16)info->fb_pitch;
    fb_bpp = info->fb_bpp;
    fb.x = 0;
    fb.y = 0;
    fb.fg = 0x00AAAAAAu;
    fb.bg = 0x00000000u;
    have_fb = 1;
    fb_clear(fb.bg);
}

void fb_disable(void)
{
    have_fb = 0;
    cursor_on = 0;
    fb.ptr = 0;
}