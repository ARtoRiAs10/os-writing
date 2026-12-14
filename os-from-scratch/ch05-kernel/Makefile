# ============================================================
# ch05-kernel/Makefile
# Automates building the boot sector + C kernel + OS image.
#
# USAGE:
#   make        → build os-image
#   make run    → build and run in QEMU
#   make clean  → remove all build artifacts
# ============================================================

# Compiler and linker settings
CC  = gcc
LD  = ld
ASM = nasm

# Flags
# -ffreestanding: no standard library, no startup code
# -m32: generate 32-bit code
# -O2: optimize (helps with code size)
# -Wall: enable warnings
CFLAGS  = -ffreestanding -fno-pie -fno-pic -m32 -O2 -Wall -Wextra -Werror
LDFLAGS = -m elf_i386

# Source files
C_SOURCES = $(wildcard *.c)
OBJ       = $(C_SOURCES:.c=.o)

# Default target: build everything
all: os-image

# ---- Run in QEMU ----
run: os-image
	qemu-system-x86_64 -fda os-image

# ---- Build OS image (boot sector + kernel) ----
os-image: boot/boot_sect.bin kernel.bin
	cat $^ > os-image
	@echo "OS image created: os-image ($(shell wc -c < os-image) bytes)"

# ---- Build kernel binary ----
# kernel_entry.o must come FIRST so it's at the start of the binary.
# The linker will resolve 'main' to our C kernel's main() function.
kernel.bin: entry/kernel_entry.o $(OBJ)
	$(LD) $(LDFLAGS) -o $@ -Ttext 0x1000 $^ --oformat binary
	@echo "Kernel: $@ ($(shell wc -c < $@) bytes)"

# ---- Build C object files ----
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# ---- Build assembly entry point ----
entry/kernel_entry.o: entry/kernel_entry.asm
	$(ASM) $< -f elf -o $@

# ---- Assemble boot sector ----
boot/boot_sect.bin: boot/boot_sect.asm
	$(ASM) $< -f bin -i boot/ -o $@

# ---- Disassemble kernel for debugging ----
kernel.dis: kernel.bin
	ndisasm -b 32 $< > $@
	@echo "Disassembly: kernel.dis"

# ---- Clean up ----
clean:
	rm -f *.bin *.o *.dis os-image
	rm -f entry/*.o boot/*.bin

.PHONY: all run clean
