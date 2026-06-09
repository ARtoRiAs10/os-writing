ASM = nasm
QEMU = qemu-system-x86_64

all: boot_sector_raw.bin

%.bin: %.asm
	$(ASM) $< -f bin -o $@

run: boot_sector_raw.bin
	$(QEMU) -fda boot_sector_raw.bin

clean:
	rm -f *.bin

.PHONY: all run clean
