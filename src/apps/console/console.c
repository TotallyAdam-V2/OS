

#include "common.h"

void _start(void) __attribute__((noreturn));

static char cmdline[256];
static char listbuf[1024];
static char filebuf[4096];
static char cwdbuf[128];
static char *args[8];
static int swallow_lf;

static int tokenize(char *s)
{
    int n = 0;

    while (*s) {
        while (*s == ' ' || *s == '\t') s++;
        if (!*s) break;

        if (n < 8) args[n] = s;
        n++;
        while (*s && *s != ' ' && *s != '\t') s++;
        if (*s) *s++ = 0;
    }
    return n;
}

static int readline(char *buf, int max)
{
    int len = 0;

    for (;;) {
        char c = sys_getc();
        if (swallow_lf) {
            swallow_lf = 0;
            if (c == '\n') continue;
        }

        if (c == '\r' || c == '\n') {
            if (c == '\r') swallow_lf = 1;
            sputs("\n");
            buf[len] = 0;
            return len;
        }
        if (c == '\b') {
            if (len) {
                len--;
                sputs("\b \b");
            }
            continue;
        }
        if (c < 32 || c > 126) continue;

        if (len + 1 < max) {
            buf[len++] = c;
            sys_write(buf + len - 1, 1);
        }
    }
}

static void prompt(void)
{
    sys_getcwd(cwdbuf, sizeof(cwdbuf));
    sputs(cwdbuf);
    sputs("> ");
}

static void help(void)
{
    sputs("Commands:\n");
    sputs("  help              show this list\n");
    sputs("  pwd               print current directory\n");
    sputs("  ls [path]         list a directory (default: cwd)\n");
    sputs("  cd <path>         change directory\n");
    sputs("  cat <file>        print a file\n");
    sputs("  run <file.bin>    run a kernel-space program\n");
    sputs("  exec <file.elf>   run a userspace program\n");
    sputs("  clear             clear the VGA screen\n");
    sputs("  emergency_vga     switch to VGA text mode (test)\n");
    sputs("  demo              run the original boot demo\n");
    sputs("  ver               print version\n");
    sputs("  panic             trigger a kernel panic and recovery\n");
    sputs("  exit              stop the OS\n");
#if DEV_BUILD
    sputs("DEV ONLY:\n");
    sputs("  memory_corruption         corrupt memory, then panic\n");
    sputs("  memory_corruption_nopanic corrupt memory without panicking\n");
    sputs("  memory_half_deletion     delete half the scratch RAM :D\n");
#endif
}

static void cmd_ls(const char *path)
{
    int n = sys_list(path ? path : 0, listbuf, sizeof(listbuf));
    if (n < 0) {
        sputs("ls: cannot read directory\n");
    } else if (n == 0) {
        sputs("(empty)\n");
    } else {
        sys_write(listbuf, (u32)n);
    }
}

static void cmd_cat(const char *path)
{
    int n = sys_read_file(path, filebuf, sizeof(filebuf) - 1);
    if (n <= 0) {
        sputs("cat: cannot read file\n");
        return;
    }
    sys_write(filebuf, (u32)n);
    if (filebuf[n - 1] != '\n') sputs("\n");
}

static void cmd_cd(const char *path)
{
    if (!path || sys_chdir(path) != 0)
        sputs("cd: no such directory\n");
}

static void cmd_run(const char *path)
{
    if (!path) { sputs("run: missing .bin path\n"); return; }
    if (sys_run_bin(path) != 0)
        sputs("run: could not load kernel-space program\n");
}

static void cmd_exec(const char *path)
{
    if (!path) { sputs("exec: missing .elf path\n"); return; }
    if (sys_exec(path) != 0) {
        sputs("exec: could not load userspace program\n");
        return;
    }
    sputs("[console] program returned, shell restored\n");
}

static void demo(void)
{
    sputs("[demo] listing /bin...\n");
    cmd_ls("/bin");
    sputs("[demo] exec /bin/hello.elf\n");
    cmd_exec("/bin/hello.elf");
    sputs("[demo] run /bin/run.bin\n");
    cmd_run("/bin/run.bin");
    sputs("[demo] exec /bin/drivers/video.elf\n");
    cmd_exec("/bin/drivers/video.elf");
    sys_chdir("/user");
}

void _start(void)
{
    sputs("=== OS console 1.0 (/bin/console.elf, Ring 3) ===\n");
    sputs("Type 'help' for commands. Input works in this terminal or the SDL window.\n");
    help();

    for (;;) {
        prompt();
        readline(cmdline, sizeof(cmdline));
        int argc = tokenize(cmdline);
        if (argc == 0) continue;

        const char *cmd = args[0];
        const char *arg = argc > 1 ? args[1] : 0;

        if (scmp(cmd, "help") == 0 || scmp(cmd, "?") == 0) {
            help();
        } else if (scmp(cmd, "pwd") == 0) {
            sys_getcwd(cwdbuf, sizeof(cwdbuf));
            sputs(cwdbuf);
            sputs("\n");
        } else if (scmp(cmd, "ls") == 0) {
            cmd_ls(arg);
        } else if (scmp(cmd, "cd") == 0) {
            cmd_cd(arg);
        } else if (scmp(cmd, "cat") == 0) {
            cmd_cat(arg);
        } else if (scmp(cmd, "run") == 0) {
            cmd_run(arg);
        } else if (scmp(cmd, "exec") == 0) {
            cmd_exec(arg);
        } else if (scmp(cmd, "clear") == 0) {
            sys_clear();
        } else if (scmp(cmd, "emergency_vga") == 0) {
            sys_emergency_vga();
        } else if (scmp(cmd, "demo") == 0) {
            demo();
        } else if (scmp(cmd, "ver") == 0) {
            sputs("OS console 1.0 - VFS, ELF64/BIN loaders, syscall\n");
        } else if (scmp(cmd, "panic") == 0) {
            sys_panic();
#if DEV_BUILD
        } else if (scmp(cmd, "memory_corruption") == 0) {
            sputs("[DEV] injecting memory corruption with panic...\n");
            sys_mem_corrupt(1);
        } else if (scmp(cmd, "memory_corruption_nopanic") == 0) {
            sputs("[DEV] injecting memory corruption without panic...\n");
            sys_mem_corrupt(0);
            sputs("[DEV] corruption injected; no panic requested\n");
        } else if (scmp(cmd, "memory_half_deletion") == 0) {
            sputs("[DEV] deleting half the scratch RAM, casually...\n");
            sys_mem_half_delete();
#endif
        } else if (scmp(cmd, "exit") == 0) {
            sputs("goodbye\n");
            sys_exit(0);
        } else {
            sputs("unknown command: ");
            sputs(cmd);
            sputs(" (try help)\n");
        }
    }
}
