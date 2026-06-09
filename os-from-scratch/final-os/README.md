# SimpleOS — Final Complete Implementation

A fully integrated x86 operating system demonstrating every concept from the book,
running in 32-bit Protected Mode with an interactive shell.

---

## Features

| Subsystem | Implementation |
|-----------|---------------|
| **Bootloader** | 2-stage: BIOS boot sector → PM switch → kernel |
| **CPU Mode** | 32-bit Protected Mode via GDT |
| **Memory** | Flat 4 GB model; direct physical addressing |
| **Interrupts** | Full IDT (256 entries); PIC remapped; ISR/IRQ stubs |
| **Timer** | PIT at 1000 Hz; tick counter; sleep_ms() |
| **Screen** | VGA text 80×25; hardware cursor; scrolling; colour |
| **Keyboard** | PS/2 scan code → ASCII; shift/caps; ring buffer |
| **Disk** | ATA PIO; LBA28; read/write sectors |
| **Filesystem** | SFS: superblock, BAT, directory, data blocks |
| **Processes** | Round-Robin scheduler; PCB; context switch |
| **Shell** | Interactive: ls, cat, write, rm, ps, help... |

---

## Build & Run

```bash
cd final-os

# Build and run
make run

# Build only
make

# Clean
make clean

# Debug (QEMU + GDB)
make debug
```

### Requirements
```bash
sudo apt-get install nasm gcc build-essential qemu-system-x86 gdb
```

---

## Shell Commands

Once booted, you'll see the SimpleOS shell prompt. Available commands:

| Command | Description |
|---------|-------------|
| `help` | List all commands |
| `clear` | Clear the screen |
| `about` | OS information |
| `uptime` | System uptime in ticks |
| `ps` | List running processes |
| `ls` | List files on disk |
| `cat <file>` | Print file contents |
| `write <file>` | Write text to a file |
| `rm <file>` | Delete a file |
| `format` | Format the filesystem (WARNING: erases data!) |
| `mem` | Show memory map |
| `halt` | Halt the CPU |
| `reboot` | Restart the machine |

---

## Directory Layout

```
final-os/
├── Makefile                    Master build system
├── README.md                   This file
├── boot/
│   └── boot_sect.asm           2-stage bootloader (16-bit → 32-bit)
├── kernel/
│   ├── kernel_entry.asm        Assembly trampoline → kernel_main()
│   ├── kernel.c                Main kernel: init + shell
│   ├── util.c / util.h         String/memory utilities
├── drivers/
│   ├── low_level.c / .h        Port I/O primitives
│   ├── interrupts.c / .h       IDT, PIC, ISR/IRQ dispatcher
│   ├── interrupts_asm.asm      ISR/IRQ stubs (assembly)
│   ├── timer.c / .h            PIT 8253 driver
│   ├── screen/
│   │   └── screen.c / .h       VGA text driver
│   ├── keyboard/
│   │   └── keyboard.c / .h     PS/2 keyboard driver
│   └── disk/
│       └── ata.c / .h          ATA PIO disk driver
├── filesystem/
│   └── fs.c / fs.h             Simple flat filesystem (SFS)
└── processes/
    ├── process.c / .h          Round-robin scheduler
    └── context_switch.asm      Low-level context switch
```

---

## Boot Sequence

```
1. BIOS loads boot_sect.bin to 0x7C00
2. Boot sector (16-bit Real Mode):
     a. Save boot drive number
     b. Set up stack at 0x9000
     c. Print "Loading kernel..."
     d. Load 31 sectors from disk to 0x1000
     e. Call switch_to_pm:
          - cli (disable interrupts)
          - lgdt [gdt_descriptor]
          - set CR0 bit 0 (PE)
          - far jump → flush pipeline
3. 32-bit Protected Mode:
     a. Update all segment registers
     b. Set stack at 0x90000
     c. Clear screen
     d. Jump to 0x1000 (kernel)
4. kernel_entry.asm at 0x1000:
     - call kernel_main
5. kernel_main():
     a. clear_screen()
     b. init_idt()      → IDT + PIC remap + sti
     c. init_timer()    → PIT at 1000 Hz
     d. init_keyboard() → PS/2 driver
     e. init_ata()      → Disk detection
     f. fs_mount()      → Load filesystem
     g. init_scheduler()→ Round-robin scheduler
     h. Enter shell loop
```

---

## Filesystem (SFS) Layout

```
Disk sectors:
  0       Boot sector
  1       Superblock (magic, counters)
  2-3     Block Allocation Table (bitmap)
  4-7     Directory (32 entries × 32 bytes)
  8+      Data blocks (512 bytes each)
```

---

## Process Scheduler

```
Processes created at boot:
  PID 1: idle     — background task
  PID 2: shell    — interactive (kernel_main itself)

Timer IRQ fires every 1ms:
  → scheduler_tick() marks current READY
  → schedule() picks next READY process
  → do_context_switch() saves old regs, loads new
  → CPU resumes the new process
```

---

## Extending SimpleOS

### Add a new shell command
In `kernel/kernel.c`, add a branch in `process_command()`:
```c
else if (str_cmp(cmd, "mycommand") == 0) {
    print("Hello from my command!\n");
}
```

### Add a new driver
1. Create `drivers/mydriver.c` and `drivers/mydriver.h`
2. The Makefile automatically includes all `.c` files via wildcards
3. Call `init_mydriver()` from `kernel_main()`

### Add a new process
```c
void my_background_task(void) {
    while (1) {
        // Do periodic work
        sleep_ms(1000);
    }
}

// In kernel_main():
create_process(my_background_task, "mytask");
```

---

## Debugging

```bash
# QEMU monitor commands (in the terminal after make run):
info registers       # Show CPU registers
info mem             # Show memory mappings
xp /20b 0x7c00       # Examine 20 bytes at 0x7C00

# GDB + QEMU:
make debug
# Then in gdb:
(gdb) break kernel_main
(gdb) continue
(gdb) info registers
(gdb) x/20x 0xB8000     # Show video memory
```
