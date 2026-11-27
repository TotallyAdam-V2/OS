

#include "regs.h"
#include "printf.h"
#include "types.h"

void dump_regs(void)
{
    regs_t r;
    capture_regs(&r);

    u16 glimit = (u16)r.gdtr[0] | (u16)((u16)r.gdtr[1] << 8);
    u64 gbase = 0;
    for (int i = 9; i >= 2; i--)
        gbase = (gbase << 8) | r.gdtr[i];

    serial_printf("\r\n");
    serial_printf(" RAX=%016llx RBX=%016llx RCX=%016llx RDX=%016llx\r\n",
                  r.rax, r.rbx, r.rcx, r.rdx);
    serial_printf(" RSI=%016llx RDI=%016llx RBP=%016llx RSP=%016llx\r\n",
                  r.rsi, r.rdi, r.rbp, r.rsp);
    serial_printf(" RFLAGS=%016llx CR0=%016llx CR2=%016llx CR3=%016llx\r\n",
                  r.rflags, r.cr0, r.cr2, r.cr3);
    serial_printf(" CS=%04x DS=%04x ES=%04x FS=%04x GS=%04x SS=%04x\r\n",
                  r.cs, r.ds, r.es, r.fs, r.gs, r.ss);
    serial_printf(" GDTR base=%016llx limit=%04x\r\n", gbase, glimit);
}
