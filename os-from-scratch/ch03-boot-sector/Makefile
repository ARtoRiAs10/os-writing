ASM  = nasm
QEMU = qemu-system-x86_64

BINS = hello_bios.bin hello_string.bin disk_read_demo.bin

all: $(BINS)

%.bin: %.asm
	$(ASM) $< -f bin -o $@

run-hello: hello_bios.bin
	$(QEMU) -fda hello_bios.bin

run-string: hello_string.bin
	$(QEMU) -fda hello_string.bin

run-disk: disk_read_demo.bin
	$(QEMU) -fda disk_read_demo.bin

clean:
	rm -f *.bin

.PHONY: all run-hello run-string run-disk clean
