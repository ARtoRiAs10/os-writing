ASM  = nasm
QEMU = qemu-system-x86_64

all: pm_demo.bin

pm_demo.bin: protected_mode_demo.asm
	$(ASM) $< -f bin -o $@

run: pm_demo.bin
	$(QEMU) -fda pm_demo.bin

clean:
	rm -f *.bin

.PHONY: all run clean
