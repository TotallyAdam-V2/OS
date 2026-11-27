

#include "common.h"

void _start(void) __attribute__((noreturn));

void _start(void)
{
    sputs("[DRIVER:ELF] keyboard driver active (Ring 3)\n");
    sys_exit(0);
}
