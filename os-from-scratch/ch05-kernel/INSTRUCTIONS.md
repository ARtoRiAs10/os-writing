# Chapter 5 — Writing, Building & Loading Your C Kernel

## Key Concepts

### Why C for a Kernel?
Assembly is powerful but tedious. Each line of C maps to multiple assembly instructions the compiler generates for you. The compiler also handles:
- Register allocation
- Stack frame management
- Function calling conventions
- Portability (porting to ARM/RISC is easier from C than from x86 assembly)

The downside: the compiler controls the output format, which means we need an assembly trampoline to guarantee we hit `main()`.

### Compilation Pipeline
```
kernel.c
    │
    ▼  gcc -ffreestanding -m32 -c kernel.c -o kernel.o
kernel.o  ← object file (ELF format, relative addresses)
    │
    ▼  ld -m elf_i386 -Ttext 0x1000 kernel_entry.o kernel.o --oformat binary
kernel.bin  ← raw machine code, addresses from 0x1000
    │
    ▼  cat boot_sect.bin kernel.bin > os-image
os-image  ← what QEMU boots
```

### `-ffreestanding` Flag
Tells GCC: "There is no standard library. Don't use libc. Don't expect `_start`."
Without this, GCC inserts startup code that tries to call C runtime functions that don't exist in our kernel.

### `-Ttext 0x1000`
Tells the linker: "Assume this code will be loaded at virtual address 0x1000."
This makes all internal label addresses offset correctly from 0x1000.

Must match `KERNEL_OFFSET equ 0x1000` in the boot sector!

### The Linker's Role
The linker (`ld`):
1. Takes multiple `.o` object files
2. Resolves cross-file labels (`[extern main]` → actual address)
3. Concatenates and adjusts addresses
4. Outputs a single flat binary (with `--oformat binary`)

### Object Files vs Binaries
| Format | Contains | Used for |
|--------|----------|---------|
| `.o` (ELF) | Relocatable code + metadata | Linking step |
| `.bin` (raw) | Pure machine code | CPU execution |

### The `kernel_entry.asm` Trampoline
```nasm
[bits 32]
[extern main]   ; Tell assembler: main is defined elsewhere
call main       ; Call the C kernel
jmp $           ; Hang if main returns
```

Built as ELF object (`-f elf`) so the linker can resolve `main`.
Linked **first** so it's at address 0x1000 — the first thing that runs.

### C Stack Frame (what the compiler generates)
Every C function starts by saving the caller's stack frame:
```nasm
push ebp        ; Save caller's base pointer
mov  ebp, esp   ; Our stack frame base = current stack top
sub  esp, N     ; Allocate N bytes for local variables
```
Local variables live below `ebp`:
- First local variable → `[ebp - 4]`
- Second local variable → `[ebp - 8]`
- etc.

Function arguments live above `ebp` (pushed by caller):
- First argument → `[ebp + 8]`
- Second argument → `[ebp + 12]`

### Calling Conventions (C default: `cdecl`)
```c
// Caller pushes arguments RIGHT-TO-LEFT
// Callee: return value in EAX
// Callee must preserve: EBX, ESI, EDI, EBP
// Caller cleans up the stack after call
int result = add(3, 4);
```
```nasm
push 4          ; Second arg (pushed first, right-to-left)
push 3          ; First arg
call add        ; Call the function
add  esp, 8    ; Caller cleans up 2 × 4-byte args
; result is in EAX
```

### Pointers in C
```c
// Pointer to video memory — no malloc needed, it's a hardware address
char *vidmem = (char*) 0xB8000;

// Write a character directly to screen position (0, 0)
vidmem[0] = 'H';    // ASCII character
vidmem[1] = 0x0F;   // Attribute: white on black

// Dereferencing
*vidmem = 'H';          // Same as vidmem[0]
*(vidmem + 1) = 0x0F;   // Same as vidmem[1]
```

### Make Build System
```makefile
# Pattern rules: %.o from %.c (any C file → object file)
%.o: %.c
    gcc -ffreestanding -m32 -c $< -o $@
    # $< = first dependency (the .c file)
    # $@  = target (the .o file)
    # $^  = all dependencies

# Default target (top of Makefile = default)
all: os-image

# Phony targets (not real files)
.PHONY: all run clean
```

## Files in This Chapter
| File | Purpose |
|------|---------|
| `entry/kernel_entry.asm` | Assembly trampoline: calls `main()` |
| `kernel.c` | Simple C kernel demonstrating video output |
| `boot/boot_sect.asm` | Boot sector: loads kernel, switches PM |
| `Makefile` | Automates the full build |

## Build & Run
```bash
cd ch05-kernel
make        # Build os-image
make run    # Build and launch in QEMU
make clean  # Remove build artifacts
```

Or manually:
```bash
# 1. Compile C kernel
gcc -ffreestanding -m32 -c kernel.c -o kernel.o

# 2. Assemble entry point (ELF format for linking)
nasm entry/kernel_entry.asm -f elf -o entry/kernel_entry.o

# 3. Link into flat binary at address 0x1000
ld -m elf_i386 -o kernel.bin -Ttext 0x1000 \
   entry/kernel_entry.o kernel.o --oformat binary

# 4. Assemble boot sector
nasm boot/boot_sect.asm -f bin -o boot/boot_sect.bin

# 5. Create OS image
cat boot/boot_sect.bin kernel.bin > os-image

# 6. Run
qemu-system-x86_64 -fda os-image
```

## Pre-processor Directives
```c
#define MAX_ROWS 25         // Constant (no type, just text substitution)
#define VIDEO (char*)0xB8000 // Macro

#ifdef DEBUG
  // Only compiled if DEBUG is defined
  print_debug_info();
#endif
```
Compile with: `gcc -DDEBUG -c kernel.c -o kernel.o`

## Header Files
```c
// screen.h — interface (declarations only)
void print(const char *msg);
void clear_screen(void);

// screen.c — implementation
#include "screen.h"
void print(const char *msg) { /* ... */ }
```
Use `#include "screen.h"` in other `.c` files that need screen functions.

## Common Mistakes
1. **Wrong link order** — `kernel_entry.o` must come before `kernel.o` → ensures entry is at 0x1000.
2. **Wrong `-Ttext`** — must match `KERNEL_OFFSET` in boot sector.
3. **Using stdlib** — don't `#include <stdio.h>` or `malloc()` — no libc in freestanding.
4. **Forgetting `-m32`** — 64-bit kernel code won't run from a 32-bit boot sector.
5. **Missing `--oformat binary`** — default ELF output won't run directly on CPU.
