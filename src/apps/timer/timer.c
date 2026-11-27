

#include "module_api.h"

void module_main(kernel_api_t *api);

void module_main(kernel_api_t *api)
{
    api->vga("[DRIVER:BIN] timer driver active (kernel space)\n");
    api->serial("[DRIVER:BIN] timer driver active (kernel space)\r\n");
}
