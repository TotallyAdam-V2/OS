

#include "kb.h"
#include "io.h"
#include "types.h"

#define COM1       0x3F8u
#define KB_STATUS  0x64u
#define KB_DATA    0x60u
#define KBUF_SIZE  256u

static int shifted;
static char kbuf[KBUF_SIZE];
static u32 kbuf_head;
static u32 kbuf_tail;

static void kbuf_put(char c)
{
    u32 next = (kbuf_head + 1u) % KBUF_SIZE;
    if (next == kbuf_tail) return;
    kbuf[kbuf_head] = c;
    kbuf_head = next;
}

static int kbuf_get(char *out)
{
    if (kbuf_head == kbuf_tail) return 0;
    *out = kbuf[kbuf_tail];
    kbuf_tail = (kbuf_tail + 1u) % KBUF_SIZE;
    return 1;
}

static char scancode_to_ascii(u8 sc, int shift)
{
    switch (sc) {

    case 0x02: return shift ? '!' : '1';
    case 0x03: return shift ? '@' : '2';
    case 0x04: return shift ? '#' : '3';
    case 0x05: return shift ? '$' : '4';
    case 0x06: return shift ? '%' : '5';
    case 0x07: return shift ? '^' : '6';
    case 0x08: return shift ? '&' : '7';
    case 0x09: return shift ? '*' : '8';
    case 0x0A: return shift ? '(' : '9';
    case 0x0B: return shift ? ')' : '0';

    case 0x0C: return shift ? '_' : '-';
    case 0x0D: return shift ? '+' : '=';
    case 0x1A: return shift ? '{' : '[';
    case 0x1B: return shift ? '}' : ']';
    case 0x2B: return shift ? '|' : '\\';
    case 0x27: return shift ? ':' : ';';
    case 0x28: return shift ? '"' : '\'';
    case 0x29: return shift ? '~' : '`';
    case 0x33: return shift ? '<' : ',';
    case 0x34: return shift ? '>' : '.';
    case 0x35: return shift ? '?' : '/';
    case 0x39: return ' ';

    case 0x1C: return '\n';
    case 0x0E: return '\b';

    case 0x10: return shift ? 'Q' : 'q';
    case 0x11: return shift ? 'W' : 'w';
    case 0x12: return shift ? 'E' : 'e';
    case 0x13: return shift ? 'R' : 'r';
    case 0x14: return shift ? 'T' : 't';
    case 0x15: return shift ? 'Y' : 'y';
    case 0x16: return shift ? 'U' : 'u';
    case 0x17: return shift ? 'I' : 'i';
    case 0x18: return shift ? 'O' : 'o';
    case 0x19: return shift ? 'P' : 'p';
    case 0x1E: return shift ? 'A' : 'a';
    case 0x1F: return shift ? 'S' : 's';
    case 0x20: return shift ? 'D' : 'd';
    case 0x21: return shift ? 'F' : 'f';
    case 0x22: return shift ? 'G' : 'g';
    case 0x23: return shift ? 'H' : 'h';
    case 0x24: return shift ? 'J' : 'j';
    case 0x25: return shift ? 'K' : 'k';
    case 0x26: return shift ? 'L' : 'l';
    case 0x2C: return shift ? 'Z' : 'z';
    case 0x2D: return shift ? 'X' : 'x';
    case 0x2E: return shift ? 'C' : 'c';
    case 0x2F: return shift ? 'V' : 'v';
    case 0x30: return shift ? 'B' : 'b';
    case 0x31: return shift ? 'N' : 'n';
    case 0x32: return shift ? 'M' : 'm';
    default:   return 0;
    }
}

void kb_poll(void)
{

    while (inb(COM1 + 5) & 0x01)
        kbuf_put((char)inb(COM1));

    while (inb(KB_STATUS) & 0x01) {
        u8 sc = inb(KB_DATA);

        if (sc == 0x2A || sc == 0x36) { shifted = 1; continue; }
        if (sc == 0xAA || sc == 0xB6) { shifted = 0; continue; }
        if (sc & 0x80) continue;

        char c = scancode_to_ascii(sc, shifted);
        if (c) kbuf_put(c);
    }
}

char kb_getc(void)
{
    char c;
    for (;;) {
        kb_poll();
        if (kbuf_get(&c)) return c;
    }
}
