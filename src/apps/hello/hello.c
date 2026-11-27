

#include "common.h"

void _start(void) __attribute__((noreturn));

void _start(void)
{
    sputs("Hello from /bin/hello.elf (Ring 3, syscall)!\n");
    sys_exit(0);
}
