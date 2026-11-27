#ifndef OS_GDT_H
#define OS_GDT_H

void gdt_init(void);

void syscall_msr_init(void);

void dev_gdt_corrupt(void);
void dev_gdt_restore(void);

#endif
