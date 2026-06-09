# Chapter 2 — Computer Architecture & the Boot Process

## Key Concepts

### What Happens When You Power On?
1. CPU resets and begins executing from a fixed address (set by hardware).
2. **BIOS** (Basic Input/Output System) runs from ROM — it tests hardware (POST).
3. BIOS searches each storage device for a **boot sector**.
4. Boot sector = first 512-byte sector of a disk.
5. BIOS checks the **last two bytes** for the magic number `0xAA55`.
6. If found, BIOS loads those 512 bytes to physical address **`0x7C00`** and jumps to it.
7. Your code now has full CPU control.

### Memory Layout at Boot
```
0x00000  +---------------------------+
         | Interrupt Vector Table     |  1 KB  (256 × 4-byte vectors)
0x00400  +---------------------------+
         | BIOS Data Area             |  256 B
0x00500  +---------------------------+
         | Free / usable              |
0x07C00  +---------------------------+
         | Your Boot Sector           |  512 B  ← BIOS loads here
0x07E00  +---------------------------+
         | Free (≈ 638 KB)            |
0x9FC00  +---------------------------+
         | Extended BIOS Data Area    |  639 KB
0xA0000  +---------------------------+
         | Video Memory (VGA)         |  128 KB
0xC0000  +---------------------------+
         | BIOS ROM                   |  256 KB
0x100000 +---------------------------+
         | Extended memory (> 1 MB)   |
```

### Hexadecimal — Why It Matters
- CPUs store everything as **bits** (0 or 1).
- Grouping 4 bits → one hex digit (0–F).
- A byte (8 bits) = two hex digits: `0xFF` = `11111111` binary = 255 decimal.
- Hex is compact and maps directly to memory: each hex digit = 4 bits.

| Binary       | Hex   | Decimal |
|--------------|-------|---------|
| `0000`       | `0x0` | 0       |
| `1010`       | `0xA` | 10      |
| `1111`       | `0xF` | 15      |
| `1111 1111`  | `0xFF`| 255     |

### The Magic Number `0xAA55`
- Stored **little-endian**: byte 510 = `0x55`, byte 511 = `0xAA`.
- x86 is little-endian: least-significant byte stored at lowest address.
- `0xAA55` in binary = `1010 1010 0101 0101` — an alternating pattern, easy to detect.

### CPU Emulators vs Virtualisation
| Tool | Type | Use Case |
|------|------|----------|
| **QEMU** | Emulator (software CPU) | Best for OS dev & debugging |
| **Bochs** | Emulator (x86-specific) | Great debugger built in |
| **VirtualBox** | Virtualiser | Fast, but harder to debug |

Emulators translate each instruction in software → slower but more debuggable.

## Files in This Chapter
| File | Purpose |
|------|---------|
| `boot_sector_raw.asm` | Minimal valid boot sector — infinite loop + magic number |

## Build & Run
```bash
# Assemble
nasm boot_sector_raw.asm -f bin -o boot_sector_raw.bin

# Verify size is exactly 512 bytes
ls -l boot_sector_raw.bin

# View hex dump — last two bytes should be 55 AA
od -t x1 -A n boot_sector_raw.bin | tail -2

# Run in QEMU (machine will appear to hang — that's the infinite loop working!)
qemu-system-x86_64 -fda boot_sector_raw.bin
```

## Quick Quiz
1. Why does BIOS load code to `0x7C00` instead of `0x0`?
2. What happens if the magic number is missing?
3. Why is `0xAA55` stored as bytes `55 AA` on disk?
4. What is the maximum size of code that can be in a boot sector?

## Answers
1. `0x0` is occupied by the Interrupt Vector Table; `0x7C00` is guaranteed free.
2. BIOS skips that disk and tries the next device; if none found → "No OS found" error.
3. x86 is little-endian: the low byte (`0x55`) comes first in memory.
4. **510 bytes** — bytes 511–512 are reserved for the magic number.
