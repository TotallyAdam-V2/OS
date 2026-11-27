

#include "module_api.h"

void module_main(kernel_api_t *api);

void module_main(kernel_api_t *api)
{
    api->vga("[BIN] run.bin executing in kernel space (Ring 0)\n");
    api->serial("[BIN] run.bin executing in kernel space (Ring 0)\r\n");
}
