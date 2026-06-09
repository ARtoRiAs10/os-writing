# OS From Scratch — A Complete Learning Repository

A chapter-by-chapter implementation of a simple x86 operating system, based on
*"Writing a Simple Operating System — from Scratch"* by Nick Blundell (University of Birmingham).

Every chapter builds on the previous. Each directory contains working code, a
detailed `INSTRUCTIONS.md`, and clear comments explaining the *why*, not just the *what*.

---

## Repository Structure

```
os-from-scratch/
├── ch02-boot-process/          Chapter 2: Boot process, BIOS, magic number
├── ch03-boot-sector/           Chapter 3: Assembly, BIOS calls, disk I/O
│   ├── print/                     String + hex printing routines
│   └── disk/                      Disk sector loader
├── ch04-protected-mode/        Chapter 4: GDT, 32-bit PM switch
│   ├── gdt/                       Global Descriptor Table
│   └── print_pm/                  VGA direct write (no BIOS)
├── ch05-kernel/                Chapter 5: C kernel, linker, Make
│   ├── entry/                     Assembly trampoline to main()
│   └── boot/                      Boot sector that loads the kernel
├── ch06-drivers/               Chapter 6: Device drivers + filesystem
│   ├── screen/                    VGA text mode driver
│   ├── keyboard/                  PS/2 keyboard driver
│   ├── disk/                      ATA PIO disk driver
│   └── filesystem/                Simple flat filesystem (SFS)
├── ch07-processes/             Chapter 7: Processes + scheduler
└── final-os/                   Complete OS with all features
    ├── boot/                      Boot sector
    ├── kernel/                    Kernel entry + main
    ├── drivers/                   All device drivers
    ├── filesystem/                SFS filesystem
    └── processes/                 Process scheduler
```

---

## Prerequisites

### Tools Required
```bash
# Ubuntu / Debian
sudo apt-get install nasm gcc build-essential qemu-system-x86 gdb

# macOS (with Homebrew)
brew install nasm x86_64-elf-gcc x86_64-elf-binutils qemu

# Verify
nasm --version     # >= 2.14
gcc  --version     # >= 7.0
qemu-system-x86_64 --version
```

### Optional (for debugging)
```bash
sudo apt-get install gdb bochs bochs-x
```

---

## Quick Start

### Run the Complete OS
```bash
cd final-os
make run
```
This builds everything and launches QEMU. You'll see the SimpleOS shell.

### Run Individual Chapters
```bash
# Chapter 2 — Boot sector
cd ch02-boot-process
nasm boot_sector_raw.asm -f bin -o boot_sector_raw.bin
qemu-system-x86_64 -fda boot_sector_raw.bin
# (machine appears to hang — that's the infinite loop working!)

# Chapter 3 — Hello World
cd ch03-boot-sector
nasm hello_string.asm -f bin -o hello_string.bin
qemu-system-x86_64 -fda hello_string.bin

# Chapter 4 — Protected Mode
cd ch04-protected-mode
nasm protected_mode_demo.asm -f bin -o pm_demo.bin
qemu-system-x86_64 -fda pm_demo.bin

# Chapter 5 — C Kernel
cd ch05-kernel
make run
```

---

## Learning Path

Read each `INSTRUCTIONS.md` before looking at the code.
Build and run each chapter before moving to the next.

| Chapter | Topic | What You Learn |
|---------|-------|----------------|
| [Ch 2](ch02-boot-process/INSTRUCTIONS.md) | Boot Process | BIOS, magic number, memory map |
| [Ch 3](ch03-boot-sector/INSTRUCTIONS.md) | Boot Sector Assembly | x86 asm, BIOS INT, disk I/O |
| [Ch 4](ch04-protected-mode/INSTRUCTIONS.md) | Protected Mode | GDT, mode switch, video memory |
| [Ch 5](ch05-kernel/INSTRUCTIONS.md) | C Kernel | Compilation, linking, Make |
| [Ch 6](ch06-drivers/INSTRUCTIONS.md) | Device Drivers | Screen, keyboard, timer, disk, FS |
| [Ch 7](ch07-processes/INSTRUCTIONS.md) | Processes | PCB, scheduler, context switch |
| [Final OS](final-os/README.md) | Complete OS | All of the above, integrated |

---

## Key Concepts Summary

### Boot Sequence
```
Power on → BIOS POST → Find boot sector (0xAA55) → Load to 0x7C00
→ Your code! (16-bit Real Mode)
→ Load kernel from disk
→ Switch to 32-bit Protected Mode (GDT, CR0)
→ Jump to kernel main()
```

### Memory Map
```
0x00000  Interrupt Vector Table
0x00400  BIOS Data Area
0x07C00  Boot Sector (512 bytes)  ← BIOS loads here
0x01000  Kernel                   ← We load here
0x90000  Stack
0xB8000  VGA Text Buffer          ← Write here to display text
0xC0000  BIOS ROM
```

### Segment Selectors (Protected Mode)
```
0x00  Null descriptor (required)
0x08  Code segment (base=0, limit=4GB, execute/read)
0x10  Data segment (base=0, limit=4GB, read/write)
```

### VGA Text Mode
```
Address = 0xB8000 + 2 * (row * 80 + col)
Byte 0: ASCII code
Byte 1: Attribute (background<<4 | foreground)
0x0F = white on black (default)
```

---

## Debugging Tips

### View hex dump of a binary
```bash
od -t x1 -A n boot_sector_raw.bin | head -4
# Last two bytes should be: 55 aa
```

### Disassemble a kernel binary
```bash
ndisasm -b 32 kernel.bin | head -30
```

### GDB + QEMU debugging
```bash
# Terminal 1: Start QEMU in debug mode
qemu-system-x86_64 -fda os-image -s -S

# Terminal 2: Connect GDB
gdb
(gdb) target remote :1234
(gdb) set architecture i386
(gdb) break *0x7C00    # Break at boot sector entry
(gdb) continue
```

### Bochs with debugger
```bash
# Create bochsrc:
echo 'floppya: 1_44=os-image, status=inserted
boot: a
display_library: x, options="gui_debug"' > bochsrc
bochs -f bochsrc
```

---

## Going Further

After completing this repository, explore:

- **[OSDev Wiki](https://wiki.osdev.org/)** — comprehensive reference
- **[NASM Manual](https://www.nasm.us/doc/)** — assembler documentation
- **[Intel SDM](https://software.intel.com/content/www/us/en/develop/articles/intel-sdm.html)** — CPU architecture manual
- **Minix 3** — a real educational OS (Andrew Tanenbaum)
- **xv6** (MIT) — a modern Unix-like teaching OS
- **Linux 0.01** — Linus Torvalds' original kernel (10,000 lines)

### Next OS Features to Add
- [ ] Paging / Virtual memory
- [ ] ELF executable loading
- [ ] System calls (INT 0x80 / SYSCALL)
- [ ] User mode (Ring 3) processes
- [ ] Memory allocator (`kmalloc` / `kfree`)
- [ ] ext2 filesystem support
- [ ] Network stack (NE2000 driver)
- [ ] ACPI power management

---

## Architecture Reference

### x86 Register Names
```
32-bit:  EAX  EBX  ECX  EDX  ESI  EDI  ESP  EBP  EIP
16-bit:   AX   BX   CX   DX   SI   DI   SP   BP   IP
 8-bit:   AL/AH  BL/BH  CL/CH  DL/DH
Segment:  CS  DS  SS  ES  FS  GS
Control:  CR0  CR2  CR3
```

### NASM Syntax Quick Reference
```nasm
mov eax, 5          ; EAX = 5
mov eax, [ebx]      ; EAX = memory[EBX]
mov [ebx], eax      ; memory[EBX] = EAX
add eax, ebx        ; EAX += EBX
sub esp, 16         ; ESP -= 16
push eax            ; Stack: ESP-=4, mem[ESP]=EAX
pop  eax            ; EAX=mem[ESP], ESP+=4
call label          ; push EIP, jmp label
ret                 ; pop EIP
int  0x10           ; software interrupt 16
iret                ; return from interrupt
```

---

*Built with ♥ for anyone who ever wondered what's really running underneath all that software.*
