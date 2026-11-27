#include "emergency.h"

#include "fb.h"
#include "io.h"
#include "types.h"
#include "vga.h"

static const u8 seq_regs[] = {
    0x03u, 0x00u, 0x03u, 0x00u, 0x07u
};

static const u8 crtc_regs[32] = {
    0x5Fu, 0x4Fu, 0x50u, 0x82u, 0x55u, 0x81u, 0xBFu, 0x1Fu,
    0x00u, 0x4Fu, 0x0Du, 0x0Eu, 0x00u, 0x00u, 0x00u, 0x00u,
    0x9Cu, 0x0Eu, 0x8Fu, 0x28u, 0x1Fu, 0x96u, 0xB9u, 0xA3u,
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u
};

static const u8 gfx_regs[] = {
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x10u, 0x0Eu, 0x0Fu, 0xFFu
};

static const u8 attr_regs[] = {
    0x00u, 0x01u, 0x02u, 0x03u, 0x04u, 0x05u, 0x06u, 0x07u,
    0x08u, 0x09u, 0x0Au, 0x0Bu, 0x0Cu, 0x0Du, 0x0Eu, 0x0Fu,
    0x0Cu, 0x00u, 0x0Fu, 0x08u, 0x00u
};

static const u8 dac_colors[16][3] = {
    { 0,  0,  0 }, { 0,  0, 42 }, { 0, 42,  0 }, { 0, 42, 42 },
    {42,  0,  0 }, {42,  0, 42 }, {42, 21,  0 }, {42, 42, 42 },
    {21, 21, 21 }, {21, 21, 63 }, {21, 63, 21 }, {21, 63, 63 },
    {63, 21, 21 }, {63, 21, 63 }, {63, 63, 21 }, {63, 63, 63 }
};

static void write_indexed(u16 index_port, u16 data_port, const u8 *values, u32 count)
{
    for (u32 i = 0; i < count; i++) {
        outb(index_port, (u8)i);
        outb(data_port, values[i]);
    }
}

static void write_attribute(void)
{
    (void)inb(0x3DAu);
    for (u32 i = 0; i < sizeof(attr_regs); i++) {
        outb(0x3C0u, (u8)i);
        outb(0x3C0u, attr_regs[i]);
    }
    outb(0x3C0u, 0x20u);
}

static void write_dac(void)
{
    outb(0x3C6u, 0xFFu);
    outb(0x3C8u, 0x00u);
    for (u32 i = 0; i < 16u; i++) {
        outb(0x3C9u, dac_colors[i][0]);
        outb(0x3C9u, dac_colors[i][1]);
        outb(0x3C9u, dac_colors[i][2]);
    }
}

void Emergency_VGA(void)
{
    fb_disable();

    outb(0x3C2u, 0x67u);
    write_indexed(0x3C4u, 0x3C5u, seq_regs, (u32)sizeof(seq_regs));
    outb(0x3D4u, 0x11u);
    outb(0x3D5u, 0x0Eu);
    write_indexed(0x3D4u, 0x3D5u, crtc_regs, (u32)sizeof(crtc_regs));
    write_indexed(0x3CEu, 0x3CFu, gfx_regs, (u32)sizeof(gfx_regs));
    write_dac();
    write_attribute();

    vga_use_text_mode();
    vga_set_attr(0x0Fu);
    vga_clear();
    vga_puts("EMERGENCY VGA TEXT MODE OK\n");
}
