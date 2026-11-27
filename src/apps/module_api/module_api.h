#ifndef OS_APP_MODULE_API_H
#define OS_APP_MODULE_API_H

typedef struct {
    void (*vga)(const char *);
    void (*serial)(const char *);
} kernel_api_t;

#endif
