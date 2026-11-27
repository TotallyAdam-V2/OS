CLANG ?= clang
LLD ?= ld.lld
PYTHON ?= python3

QEMU ?= $(shell command -v qemu-system-x86_64 2>/dev/null || command -v qemu-system-x86 2>/dev/null || echo qemu-system-x86_64)

ROOT := .
BUILD := build
SRC := src
KSRC := $(SRC)/kernel
ASRC := $(SRC)/apps
BOOT0_SRC := $(SRC)/boot/boot0/boot0.S
STAGE2_SRC := $(SRC)/boot/stage2/stage2.S
KENTRY_SRC := $(SRC)/boot/entry/kernel_entry.S

FSLBA ?= 160
QEMU_DISPLAY := $(if $(or $(DISPLAY),$(WAYLAND_DISPLAY)),sdl,none)
QEMU_FLAGS ?= -display $(QEMU_DISPLAY) -serial stdio -monitor none -no-reboot

KERNEL_ELF := $(BUILD)/KERNEL.ELF
FS_IMG := $(BUILD)/fs.img
OS_IMG := $(BUILD)/os.img

BOOT0_BIN := $(BUILD)/boot0.bin
STAGE2_BIN := $(BUILD)/stage2.bin
KENTRY_OBJ := $(BUILD)/kernel_entry.o
FONT_H := $(BUILD)/ssfn_font.h

KERNEL_C_SRCS := \
	$(KSRC)/ata/ata.c \
	$(KSRC)/bootmsg/bootmsg.c \
	$(KSRC)/dev/dev.c \
	$(KSRC)/elf/elf.c \
	$(KSRC)/emergency/emergency.c \
	$(KSRC)/fat/fat.c \
	$(KSRC)/fb/fb.c \
	$(KSRC)/fs/fs.c \
	$(KSRC)/gdt/gdt.c \
	$(KSRC)/heap/heap.c \
	$(KSRC)/idt/idt.c \
	$(KSRC)/kb/kb.c \
	$(KSRC)/kernel/kernel.c \
	$(KSRC)/module/module.c \
	$(KSRC)/paging/paging.c \
	$(KSRC)/panic/panic.c \
	$(KSRC)/printf/printf.c \
	$(KSRC)/regs/regs.c \
	$(KSRC)/serial/serial.c \
	$(KSRC)/splash/splash.c \
	$(KSRC)/string/string.c \
	$(KSRC)/syscall/syscall.c \
	$(KSRC)/timer/timer.c \
	$(KSRC)/user/user.c \
	$(KSRC)/vfs/vfs.c \
	$(KSRC)/vga/vga.c

KERNEL_S_SRCS := \
	$(KSRC)/cpu/cpu.S \
	$(KSRC)/ctxswitch/ctxswitch.S \
	$(KSRC)/idt/idtstub.S \
	$(KSRC)/panic/panicstub.S \
	$(KSRC)/syscall/syscall_entry.S

KERNEL_OBJS := $(patsubst $(KSRC)/%.c,$(BUILD)/obj/kernel/%.c.o,$(KERNEL_C_SRCS)) \
               $(patsubst $(KSRC)/%.S,$(BUILD)/obj/kernel/%.S.o,$(KERNEL_S_SRCS))

KINCS := -I$(BUILD) -I$(SRC)/Font -I$(KSRC) \
	-I$(KSRC)/ata -I$(KSRC)/bootinfo -I$(KSRC)/bootmsg -I$(KSRC)/config \
	-I$(KSRC)/cpu -I$(KSRC)/ctxswitch -I$(KSRC)/dev -I$(KSRC)/elf \
	-I$(KSRC)/emergency -I$(KSRC)/fat -I$(KSRC)/fb -I$(KSRC)/fs \
	-I$(KSRC)/gdt -I$(KSRC)/heap -I$(KSRC)/idt -I$(KSRC)/io \
	-I$(KSRC)/kb -I$(KSRC)/kernel -I$(KSRC)/module -I$(KSRC)/paging \
	-I$(KSRC)/panic -I$(KSRC)/printf -I$(KSRC)/regs -I$(KSRC)/serial \
	-I$(KSRC)/splash -I$(KSRC)/string -I$(KSRC)/syscall -I$(KSRC)/timer \
	-I$(KSRC)/types -I$(KSRC)/user -I$(KSRC)/vfs -I$(KSRC)/vga

AINCS := -I$(ASRC) -I$(ASRC)/common -I$(ASRC)/module_api -I$(ASRC)/console \
	-I$(ASRC)/hello -I$(ASRC)/kbd -I$(ASRC)/video -I$(ASRC)/run \
	-I$(ASRC)/timer -I$(ASRC)/net

KCFLAGS := -target x86_64-unknown-none -std=c11 -ffreestanding -fno-stack-protector -fno-pic -fno-pie -mno-sse -mno-mmx -mno-red-zone -mcmodel=small -Wall -Wextra
ACFLAGS := -target x86_64-unknown-none -std=c11 -ffreestanding -fno-builtin -fno-stack-protector -fno-pic -fno-pie -mno-sse -mno-mmx -mno-red-zone -mcmodel=small -O2 -Wno-invalid-noreturn $(AINCS)

CONSOLE_ELF := $(BUILD)/fs/BIN/CONSOLE.ELF
HELLO_ELF := $(BUILD)/fs/BIN/HELLO.ELF
KBD_ELF := $(BUILD)/fs/BIN/DRIVERS/KBD.ELF
VIDEO_ELF := $(BUILD)/fs/BIN/DRIVERS/VIDEO.ELF
RUN_BIN := $(BUILD)/fs/BIN/RUN.BIN
TIMER_BIN := $(BUILD)/fs/BIN/DRIVERS/TIMER.BIN
NET_BIN := $(BUILD)/fs/BIN/DRIVERS/NET.BIN
README := $(BUILD)/fs/USER/README.TXT
APP_TARGETS := $(CONSOLE_ELF) $(HELLO_ELF) $(KBD_ELF) $(VIDEO_ELF) $(RUN_BIN) $(TIMER_BIN) $(NET_BIN) $(README)

.PHONY: all clean run run-headless

all: $(OS_IMG)

$(FONT_H): tools/ssfn_font.h
	@mkdir -p $(dir $@)
	cp tools/ssfn_font.h "$@"

$(BUILD)/boot0.o: $(BOOT0_SRC)
	@mkdir -p $(dir $@)
	$(CLANG) -target i386-unknown-none -c $< -o $@

$(BOOT0_BIN): $(BUILD)/boot0.o
	$(LLD) -m elf_i386 --image-base=0 --oformat=binary -Ttext=0x7C00 $< -o $@

$(BUILD)/stage2.o: $(STAGE2_SRC)
	@mkdir -p $(dir $@)
	$(CLANG) -target i386-unknown-none -c $< -o $@

$(STAGE2_BIN): $(BUILD)/stage2.o
	$(LLD) -m elf_i386 --image-base=0 --oformat=binary -Ttext=0x7E00 $< -o $@

$(KENTRY_OBJ): $(KENTRY_SRC)
	@mkdir -p $(dir $@)
	$(CLANG) -target x86_64-unknown-none -c $< -o $@

$(BUILD)/obj/kernel/%.c.o: $(KSRC)/%.c $(FONT_H)
	@mkdir -p $(dir $@)
	$(CLANG) $(KCFLAGS) $(KINCS) -c $< -o $@

$(BUILD)/obj/kernel/%.S.o: $(KSRC)/%.S $(FONT_H)
	@mkdir -p $(dir $@)
	$(CLANG) $(KCFLAGS) $(KINCS) -c $< -o $@

$(KERNEL_ELF): $(KENTRY_OBJ) $(KERNEL_OBJS) linker.ld
	@mkdir -p $(dir $@)
	$(LLD) -m elf_x86_64 -T linker.ld $(KENTRY_OBJ) $(KERNEL_OBJS) -o $@

$(BUILD)/obj/app/console.o: $(ASRC)/console/console.c
	@mkdir -p $(dir $@)
	$(CLANG) $(ACFLAGS) -c $< -o $@

$(BUILD)/obj/app/hello.o: $(ASRC)/hello/hello.c
	@mkdir -p $(dir $@)
	$(CLANG) $(ACFLAGS) -c $< -o $@

$(BUILD)/obj/app/kbd.o: $(ASRC)/kbd/kbd.c
	@mkdir -p $(dir $@)
	$(CLANG) $(ACFLAGS) -c $< -o $@

$(BUILD)/obj/app/video.o: $(ASRC)/video/video.c
	@mkdir -p $(dir $@)
	$(CLANG) $(ACFLAGS) -c $< -o $@

$(BUILD)/obj/app/run.o: $(ASRC)/run/run.c
	@mkdir -p $(dir $@)
	$(CLANG) $(ACFLAGS) -c $< -o $@

$(BUILD)/obj/app/timer.o: $(ASRC)/timer/timer.c
	@mkdir -p $(dir $@)
	$(CLANG) $(ACFLAGS) -c $< -o $@

$(BUILD)/obj/app/net.o: $(ASRC)/net/net.c
	@mkdir -p $(dir $@)
	$(CLANG) $(ACFLAGS) -c $< -o $@

$(BUILD)/fs/KERNEL.ELF: $(KERNEL_ELF)
	@mkdir -p $(dir $@)
	cp $< $@

$(CONSOLE_ELF): $(BUILD)/obj/app/console.o tools/app.ld
	@mkdir -p $(dir $@)
	$(LLD) -m elf_x86_64 -T tools/app.ld $< -o $@

$(HELLO_ELF): $(BUILD)/obj/app/hello.o tools/child.ld
	@mkdir -p $(dir $@)
	$(LLD) -m elf_x86_64 -T tools/child.ld $< -o $@

$(KBD_ELF): $(BUILD)/obj/app/kbd.o tools/child.ld
	@mkdir -p $(dir $@)
	$(LLD) -m elf_x86_64 -T tools/child.ld $< -o $@

$(VIDEO_ELF): $(BUILD)/obj/app/video.o tools/child.ld
	@mkdir -p $(dir $@)
	$(LLD) -m elf_x86_64 -T tools/child.ld $< -o $@

$(RUN_BIN): $(BUILD)/obj/app/run.o tools/module.ld
	@mkdir -p $(dir $@)
	$(LLD) -m elf_x86_64 -T tools/module.ld $< -o $@

$(TIMER_BIN): $(BUILD)/obj/app/timer.o tools/module.ld
	@mkdir -p $(dir $@)
	$(LLD) -m elf_x86_64 -T tools/module.ld $< -o $@

$(NET_BIN): $(BUILD)/obj/app/net.o tools/module.ld
	@mkdir -p $(dir $@)
	$(LLD) -m elf_x86_64 -T tools/module.ld $< -o $@

$(README):
	@mkdir -p $(dir $@)
	printf 'Welcome to /user - the console starts here.\r\nType help for available commands.\r\n' > $@

$(FS_IMG): $(BUILD)/fs/KERNEL.ELF $(APP_TARGETS) tools/mkfat32.py
	$(PYTHON) tools/mkfat32.py -Root "$(BUILD)/fs" -Output "$@" -FSLba $(FSLBA)

$(OS_IMG): $(BOOT0_BIN) $(STAGE2_BIN) $(FS_IMG) tools/build_image.py
	$(PYTHON) tools/build_image.py -Boot0 "$(BOOT0_BIN)" -Stage2 "$(STAGE2_BIN)" -FileSystem "$(FS_IMG)" -Output "$@" -FSLba $(FSLBA)

run: all
	$(QEMU) -drive file="$(OS_IMG)",format=raw,if=ide -m 64 $(QEMU_FLAGS)

run-headless: all
	$(QEMU) -drive file="$(OS_IMG)",format=raw,if=ide -m 64 -display none -serial stdio -monitor none -no-reboot

clean:
	rm -rf $(BUILD)
