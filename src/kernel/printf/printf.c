

#include "printf.h"
#include "vga.h"
#include "serial.h"
#include "types.h"

typedef void (*putc_fn)(char);
typedef __builtin_va_list va_list;

#define va_start(ap, last)  __builtin_va_start(ap, last)
#define va_arg(ap, type)    __builtin_va_arg(ap, type)
#define va_end(ap)          __builtin_va_end(ap)

static void print_number(putc_fn out, u32 value, u32 base,
                         int upper, int width, char pad)
{
    char digits[16];
    const char *map = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    int count = 0;

    if (value == 0)
        digits[count++] = '0';
    while (value) {
        digits[count++] = map[value % base];
        value /= base;
    }

    int printed = count;
    while (printed < width) {
        out(pad);
        printed++;
    }
    while (count > 0)
        out(digits[--count]);
}

static void print_number64(putc_fn out, u64 value, u32 base,
                           int upper, int width, char pad)
{
    char digits[17];
    const char *map = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    int count = 0;

    if (value == 0)
        digits[count++] = '0';
    while (value) {
        digits[count++] = map[value % base];
        value /= base;
    }

    int printed = count;
    while (printed < width) {
        out(pad);
        printed++;
    }
    while (count > 0)
        out(digits[--count]);
}

static void do_format(putc_fn out, const char *fmt, va_list ap)
{
    for (const char *p = fmt; *p; p++) {
        if (*p != '%') {
            out(*p);
            continue;
        }
        p++;

        int width = 0;
        char pad = ' ';
        if (*p == '0') {
            pad = '0';
            p++;
        }
        while (*p >= '0' && *p <= '9')
            width = width * 10 + (*p++ - '0');

        int is64 = 0;
        if (p[0] == 'l' && p[1] == 'l') {
            is64 = 1;
            p += 2;
        }

        switch (*p) {
        case 's': {
            const char *s = va_arg(ap, const char *);
            if (!s) s = "(null)";
            while (*s) out(*s++);
            break;
        }
        case 'c':
            out((char)va_arg(ap, int));
            break;
        case 'd': {
            if (is64) {
                u64 v = va_arg(ap, u64);
                if (v >> 63) {
                    out('-');
                    print_number64(out, ~v + 1u, 10, 0, width, pad);
                } else {
                    print_number64(out, v, 10, 0, width, pad);
                }
            } else {
                int v = va_arg(ap, int);
                if (v < 0) {
                    out('-');
                    print_number(out, (u32)(-v), 10, 0, width, pad);
                } else {
                    print_number(out, (u32)v, 10, 0, width, pad);
                }
            }
            break;
        }
        case 'u':
            if (is64)
                print_number64(out, va_arg(ap, u64), 10, 0, width, pad);
            else
                print_number(out, va_arg(ap, u32), 10, 0, width, pad);
            break;
        case 'x':
            if (is64)
                print_number64(out, va_arg(ap, u64), 16, 0, width, pad);
            else
                print_number(out, va_arg(ap, u32), 16, 0, width, pad);
            break;
        case 'X':
            if (is64)
                print_number64(out, va_arg(ap, u64), 16, 1, width, pad);
            else
                print_number(out, va_arg(ap, u32), 16, 1, width, pad);
            break;
        case 'p':
            out('0'); out('x');
            print_number64(out, (u64)(uintptr_t)va_arg(ap, void *), 16, 0,
                           is64 ? 16 : 8, '0');
            break;
        case '%':
            out('%');
            break;
        default:
            out('%');
            out(*p);
            break;
        }
    }
}

void vga_printf(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    do_format(vga_putc, fmt, ap);
    va_end(ap);
}

void serial_printf(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    do_format(serial_putc, fmt, ap);
    va_end(ap);
}
