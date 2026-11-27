

#include "bootmsg.h"

__attribute__((used)) const char msg_handoff[] = "\r\n[BOOT] BIOS handoff - 16-bit real mode";
__attribute__((used)) const char msg_reset[]   = "\r\n[BOOT] Disk controller reset OK";
__attribute__((used)) const char msg_read[]    = "\r\n[BOOT] Kernel loaded from LBA 1";
__attribute__((used)) const char msg_gdt[]     = "\r\n[BOOT] GDT installed - 32-bit setup segments";
__attribute__((used)) const char msg_pe[]      = "\r\n[BOOT] Setting CR0.PE";
__attribute__((used)) const char msg_pm[]      = "\r\n[BOOT] Protected setup active - entering long mode";
