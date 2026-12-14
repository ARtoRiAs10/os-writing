# ch07-processes/Makefile

CC   = gcc
LD   = ld
ASM  = nasm
QEMU = qemu-system-x86_64

CFLAGS  = -ffreestanding -fno-pie -fno-pic -m32 -O0 -Wall -Wextra -Werror -Wno-unused-parameter
LDFLAGS = -m elf_i386

C_SRCS = \
    kernel.c \
    process.c \
    ../ch06-drivers/low_level.c \
    ../ch06-drivers/interrupts.c \
    ../ch06-drivers/timer.c \
    ../ch06-drivers/screen/screen.c \
    ../ch06-drivers/keyboard/keyboard.c

ASM_SRCS = \
    context_switch.asm \
    ../ch06-drivers/interrupts_asm.asm

C_OBJS   = $(C_SRCS:.c=.o)
ASM_OBJS = context_switch.o interrupts_asm.o

all: os-image

run: os-image
	$(QEMU) -fda os-image -m 32M

os-image: boot/boot_sect.bin kernel.bin
	cat $^ > os-image

kernel.bin: entry/kernel_entry.o $(ASM_OBJS) $(C_OBJS)
	$(LD) $(LDFLAGS) -o $@ -Ttext 0x1000 $^ --oformat binary

entry/kernel_entry.o: entry/kernel_entry.asm
	$(ASM) $< -f elf -o $@

context_switch.o: context_switch.asm
	$(ASM) $< -f elf -o $@

interrupts_asm.o: ../ch06-drivers/interrupts_asm.asm
	$(ASM) $< -f elf -o $@

boot/boot_sect.bin: boot/boot_sect.asm
	$(ASM) $< -f bin -i boot/ -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	find . -name "*.o" -delete
	find . -name "*.bin" -delete
	rm -f os-image kernel.bin

.PHONY: all run clean
