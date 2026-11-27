

#include "module.h"
#include "config.h"
#include "serial.h"
#include "string.h"
#include "types.h"
#include "vga.h"

typedef struct {
    void (*vga)(const char *);
    void (*serial)(const char *);
} kernel_api_t;

static void k_serial_puts(const char *s)
{
    while (*s) serial_putc(*s++);
}

int module_run(const u8 *data, u64 size)
{
    if (!data || size == 0) return 0;
    if (size > 0x8000u) return 0;

    kmemcpy((void *)(uintptr_t)MODULE_LOAD_ADDR, data, (size_t)size);

    kernel_api_t api = { vga_puts, k_serial_puts };
    void (*entry)(kernel_api_t *) =
        (void (*)(kernel_api_t *))(uintptr_t)MODULE_LOAD_ADDR;
    __asm__ volatile ("" : : "r"(&api) : "memory");
    entry(&api);
    return 1;
}
