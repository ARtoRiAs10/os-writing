# ============================================================
# final-os/Makefile — SimpleOS Build System
# USAGE: make | make run | make debug | make clean | make disasm
# ============================================================

CC   = gcc
LD   = ld
ASM  = nasm
QEMU = qemu-system-x86_64

CFLAGS  = -ffreestanding -fno-pie -fno-pic -m32 -O0 -Wall -Wextra -Werror -Wno-unused-parameter
LDFLAGS = -m elf_i386

KERNEL_OBJS = \
	kernel/kernel_entry.o \
	drivers/interrupts_asm.o \
	processes/context_switch.o \
	kernel/util.o \
	kernel/kernel.o \
	drivers/low_level.o \
	drivers/interrupts.o \
	drivers/timer.o \
	drivers/screen/screen.o \
	drivers/keyboard/keyboard.o \
	drivers/disk/ata.o \
	filesystem/fs.o \
	processes/process.o

all: os-image

run: os-image
	$(QEMU) -fda os-image -m 32M -monitor stdio

debug: os-image
	$(QEMU) -fda os-image -s -S -m 32M &
	sleep 1 && gdb -ex "target remote :1234" -ex "set arch i386"

os-image: boot/boot_sect.bin kernel.bin
	cat $^ > os-image
	@echo "Built os-image: boot=$(shell wc -c < boot/boot_sect.bin)B + kernel=$(shell wc -c < kernel.bin)B"

kernel.bin: $(KERNEL_OBJS)
	$(LD) $(LDFLAGS) -o $@ -Ttext 0x1000 $^ --oformat binary

disasm: kernel.bin
	ndisasm -b 32 $< > kernel.dis && echo "kernel.dis written"

# Boot sector: use -i to specify include path for boot/include/*.asm
boot/boot_sect.bin: boot/boot_sect.asm boot/include/*.asm
	$(ASM) $< -f bin -i boot/ -o $@

# Assembly → ELF objects
kernel/kernel_entry.o: kernel/kernel_entry.asm
	$(ASM) $< -f elf -o $@

drivers/interrupts_asm.o: drivers/interrupts_asm.asm
	$(ASM) $< -f elf -o $@

processes/context_switch.o: processes/context_switch.asm
	$(ASM) $< -f elf -o $@

# C → objects
kernel/util.o:                kernel/util.c                ;  $(CC) $(CFLAGS) -c $< -o $@
kernel/kernel.o:              kernel/kernel.c              ;  $(CC) $(CFLAGS) -c $< -o $@
drivers/low_level.o:          drivers/low_level.c          ;  $(CC) $(CFLAGS) -c $< -o $@
drivers/interrupts.o:         drivers/interrupts.c         ;  $(CC) $(CFLAGS) -c $< -o $@
drivers/timer.o:              drivers/timer.c              ;  $(CC) $(CFLAGS) -c $< -o $@
drivers/screen/screen.o:      drivers/screen/screen.c      ;  $(CC) $(CFLAGS) -c $< -o $@
drivers/keyboard/keyboard.o:  drivers/keyboard/keyboard.c  ;  $(CC) $(CFLAGS) -c $< -o $@
drivers/disk/ata.o:           drivers/disk/ata.c           ;  $(CC) $(CFLAGS) -c $< -o $@
filesystem/fs.o:              filesystem/fs.c              ;  $(CC) $(CFLAGS) -c $< -o $@
processes/process.o:          processes/process.c          ;  $(CC) $(CFLAGS) -c $< -o $@

clean:
	find . -name "*.o"   -delete
	find . -name "*.bin" -delete
	find . -name "*.dis" -delete
	rm -f os-image kernel.bin

.PHONY: all run debug disasm clean
