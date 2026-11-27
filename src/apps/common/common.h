#ifndef OS_APP_COMMON_H
#define OS_APP_COMMON_H

typedef unsigned int       u32;
typedef unsigned long long u64;
typedef unsigned char      u8;
typedef __UINTPTR_TYPE__   uintptr_t;

#define DEV_BUILD 1

static inline u64 sys_call(u64 n, u64 a, u64 b, u64 c)
{
    u64 ret;
    __asm__ volatile ("syscall"
                      : "=a"(ret)
                      : "a"(n), "D"(a), "S"(b), "d"(c)
                      : "rcx", "r11", "memory");
    return ret;
}

#define SYS_WRITE     0u
#define SYS_EXIT      1u
#define SYS_CHDIR     2u
#define SYS_GETCWD    3u
#define SYS_LIST      4u
#define SYS_READ_FILE 5u
#define SYS_EXEC      6u
#define SYS_RUN_BIN   7u
#define SYS_GETC      8u
#define SYS_CLEAR     9u
#define SYS_PANIC     10u
#define SYS_MEM_CORRUPT 11u
#define SYS_MEM_HALF_DELETE 12u
#define SYS_EMERGENCY_VGA   13u

static inline int sys_write(const char *s, u32 len)
{
    return (int)sys_call(SYS_WRITE, (u64)(uintptr_t)s, (u64)len, 0);
}

static inline void sys_exit(int code)
{
    sys_call(SYS_EXIT, (u64)(long)code, 0, 0);
    for (;;) { }
    __builtin_unreachable();
}

static inline int sys_chdir(const char *path)
{
    return (int)sys_call(SYS_CHDIR, (u64)(uintptr_t)path, 0, 0);
}

static inline u32 sys_getcwd(char *buf, u32 max)
{
    return (u32)sys_call(SYS_GETCWD, (u64)(uintptr_t)buf, (u64)max, 0);
}

static inline int sys_list(const char *path, char *buf, u32 max)
{
    return (int)sys_call(SYS_LIST, (u64)(uintptr_t)path,
                         (u64)(uintptr_t)buf, (u64)max);
}

static inline int sys_read_file(const char *path, char *buf, u32 max)
{
    return (int)sys_call(SYS_READ_FILE, (u64)(uintptr_t)path,
                         (u64)(uintptr_t)buf, (u64)max);
}

static inline int sys_exec(const char *path)
{
    return (int)sys_call(SYS_EXEC, (u64)(uintptr_t)path, 0, 0);
}

static inline int sys_run_bin(const char *path)
{
    return (int)sys_call(SYS_RUN_BIN, (u64)(uintptr_t)path, 0, 0);
}

static inline char sys_getc(void)
{
    return (char)sys_call(SYS_GETC, 0, 0, 0);
}

static inline void sys_clear(void)
{
    sys_call(SYS_CLEAR, 0, 0, 0);
}

static inline void sys_panic(void) __attribute__((noreturn));
static inline void sys_panic(void)
{
    sys_call(SYS_PANIC, 0, 0, 0);
    for (;;) { }
    __builtin_unreachable();
}

static inline int sys_mem_corrupt(int panic_after)
{
    return (int)sys_call(SYS_MEM_CORRUPT, (u64)(long)panic_after, 0, 0);
}

static inline int sys_mem_half_delete(void)
{
    return (int)sys_call(SYS_MEM_HALF_DELETE, 0, 0, 0);
}

static inline void sys_emergency_vga(void)
{
    sys_call(SYS_EMERGENCY_VGA, 0, 0, 0);
}

static inline u32 slen(const char *s)
{
    u32 n = 0;
    while (s[n]) n++;
    return n;
}

static inline void sputs(const char *s)
{
    sys_write(s, slen(s));
}

static inline int scmp(const char *a, const char *b)
{
    while (*a && *a == *b) { a++; b++; }
    return (int)(unsigned char)*a - (int)(unsigned char)*b;
}

static inline void scpy(char *dst, const char *src)
{
    while (*src) *dst++ = *src++;
    *dst = 0;
}
#endif
