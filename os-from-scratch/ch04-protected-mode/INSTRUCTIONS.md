# Chapter 4 — Entering 32-bit Protected Mode

## Key Concepts

### Why 32-bit Protected Mode?
Real mode is too limited for a real OS:
- Only 1 MB of addressable memory
- No hardware memory protection (any program can overwrite anything)
- 16-bit registers

Protected mode gives us:
- **4 GB** addressable memory (32-bit pointers)
- Hardware **memory protection** (segments with privilege levels)
- **Virtual memory** support (paging)
- More general-purpose registers (EAX, EBX, ECX, EDX, ESI, EDI + FS, GS)

### The Global Descriptor Table (GDT)
The GDT is a data structure in memory that defines **memory segments** for the CPU.

Each **Segment Descriptor** is 8 bytes and describes:
- **Base**: where the segment starts in physical memory
- **Limit**: how large the segment is
- **Access flags**: privilege level, readable/writable, executable?

```
GDT Layout (our "flat model"):
  Index 0 → Null descriptor      (required, all zeros)
  Index 1 → Code segment 0x08   (base=0, limit=4GB, execute/read)
  Index 2 → Data segment 0x10   (base=0, limit=4GB, read/write)
```

**Flat model**: both segments cover all 4 GB → no segment boundaries to worry about. Simple and effective for getting started.

### Segment Descriptor Bit Layout
```
Byte 5 (Access Byte):
  Bit 7: P   = Present (1 = segment exists)
  Bit 6-5: DPL = Descriptor Privilege Level (00 = ring 0 = kernel)
  Bit 4: S   = 1 (code/data segment, not system)
  Bit 3: E   = 1 for code (executable), 0 for data
  Bit 2: DC  = Direction/Conforming
  Bit 1: RW  = Readable (code) / Writable (data)
  Bit 0: A   = Accessed (CPU sets this)

Byte 6 (Flags + High Limit):
  Bit 7: G   = Granularity (1 = limit in 4KB pages → 4GB)
  Bit 6: DB  = 1 for 32-bit segment
  Bit 5: L   = 0 (64-bit code segment flag — not for us)
  Bit 4: AVL = Available for OS use
  Bits 3-0: Limit bits 16-19
```

### The Switch Process
```
16-bit Real Mode:
  1. cli              — disable interrupts
  2. lgdt [gdt_desc]  — tell CPU about our GDT
  3. or cr0, 1        — set Protection Enable bit in CR0
  4. jmp CODE_SEG:label — far jump to flush pipeline + update CS

32-bit Protected Mode:
  5. Update DS, SS, ES, FS, GS to DATA_SEG
  6. Set up new 32-bit stack (ESP)
  7. Jump to kernel / BEGIN_PM
```

### Why `cli` Before Switching?
BIOS set up a 16-bit Interrupt Vector Table (IVT) at address `0x0`.
In protected mode, the CPU expects an **Interrupt Descriptor Table (IDT)** instead.
If an interrupt fires between setting CR0 and setting up an IDT → **crash**.
So: disable interrupts during the transition. Re-enable only after IDT is ready.

### Why the Far Jump?
```nasm
jmp CODE_SEG:init_pm    ; Far jump
```
Modern CPUs use **pipelining** — they fetch and decode upcoming instructions
while executing the current one. After we set PE in CR0, queued 16-bit instructions
in the pipeline could execute in 32-bit mode → undefined behavior.

A far jump (to a different segment) forces the CPU to **flush its pipeline** and
re-fetch instructions in the correct mode. It also updates the CS register.

### No More BIOS!
In 32-bit protected mode, BIOS routines are **inaccessible**:
- They were written for 16-bit real mode
- Segment registers now mean something completely different
- Calling them would crash the machine

Instead, write directly to **Video Memory** at `0xB8000`:
```c
// Each cell = 2 bytes: [ASCII code] [attribute byte]
// Attribute: 0x0F = white on black
char *vidmem = (char*) 0xB8000;
vidmem[0] = 'H';        // Character
vidmem[1] = 0x0F;       // White on black
vidmem[2] = 'i';
vidmem[3] = 0x0F;
```

Screen address formula: `0xB8000 + 2 * (row * 80 + col)`

### VGA Colour Codes
```
0x0 = Black        0x8 = Dark Grey
0x1 = Blue         0x9 = Light Blue
0x2 = Green        0xA = Light Green
0x3 = Cyan         0xB = Light Cyan
0x4 = Red          0xC = Light Red
0x5 = Magenta      0xD = Light Magenta
0x6 = Brown        0xE = Yellow
0x7 = Light Grey   0xF = White

Attribute byte: 0xBF = upper nibble B (background) + lower F (foreground)
Example: 0x0F = black background, white foreground (default terminal look)
         0x4F = red background, white foreground (alarm/error look)
```

## Files in This Chapter
| File | Purpose |
|------|---------|
| `gdt/gdt.asm` | GDT with null, code, data descriptors |
| `switch_to_pm.asm` | Complete mode-switch routine |
| `print_pm/print_string_pm.asm` | 32-bit string printer (writes to 0xB8000) |
| `protected_mode_demo.asm` | Full demo: real mode → protected mode |

## Build & Run
```bash
cd ch04-protected-mode

nasm protected_mode_demo.asm -f bin -o pm_demo.bin
qemu-system-x86_64 -fda pm_demo.bin

# Expected:
# Line 1 (via BIOS): "Started in 16-bit Real Mode. Switching..."
# Then screen clears, line appears: "Successfully landed in 32-bit Protected Mode!"
```

## Segment Selector Values
When you write `mov ds, 0x10`, the CPU looks up entry at offset `0x10` in the GDT:
```
Offset 0x00 → Null descriptor
Offset 0x08 → Code descriptor  (CODE_SEG = 0x08)
Offset 0x10 → Data descriptor  (DATA_SEG = 0x10)
```
The selector's lowest 2 bits encode the **Requested Privilege Level (RPL)**,
and bit 2 selects LDT vs GDT. For kernel code, both are 0:
`0x08 = 0000 1000b` → GDT, RPL=0, offset=1 (= 1×8 = 8 bytes in)

## Common Mistakes
1. **Forgetting `cli`** → interrupt fires mid-switch → triple fault → reboot.
2. **Using a near jump** instead of far jump → pipeline not flushed → crash.
3. **Not updating all segment registers** → DS still points to real-mode segment.
4. **Trying to call BIOS** after switching → crash (BIOS is 16-bit only).
5. **GDT size off-by-one** → `lgdt` descriptor size must be `gdt_end - gdt_start - 1`.
