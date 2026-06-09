# Chapter 3 — Boot Sector Programming (16-bit Real Mode)

## Key Concepts

### 16-bit Real Mode
When an x86 CPU boots, it starts in **16-bit Real Mode** — emulating the original Intel 8086:
- Registers are 16-bit (AX, BX, CX, DX, SP, BP, SI, DI)
- Address space: up to 1 MB (`0x00000`–`0xFFFFF`)
- No memory protection — any code can access any address
- Segment registers (CS, DS, SS, ES) extend addressing via `segment × 16 + offset`

### Registers Quick Reference
```
AX = AH (high byte) + AL (low byte)   ← general purpose, return values
BX = BH + BL                           ← base, often used as pointer
CX = CH + CL                           ← counter
DX = DH + DL                           ← data, I/O port addresses
SP = Stack Pointer (top of stack)
BP = Base Pointer (bottom of stack frame)
SI = Source Index
DI = Destination Index
```

### BIOS Interrupts
Interrupts let your code call BIOS services:
```nasm
mov ah, 0x0E        ; Select BIOS function: teletype output
mov al, 'H'         ; Character to print
int 0x10            ; Call BIOS Video Services interrupt
```

| INT   | AH   | Purpose                         |
|-------|------|---------------------------------|
| 0x10  | 0x0E | Print character to screen       |
| 0x13  | 0x02 | Read sectors from disk          |
| 0x13  | 0x00 | Reset disk drive                |
| 0x16  | 0x00 | Read keystroke from keyboard    |

### Stack Mechanics
The x86 stack **grows downward** (toward lower addresses):
```
  High address  0x9000  ← BP (base pointer — set this first)
                 ...    ← stack grows downward as you push
  Low address   0x8FFE  ← SP after pushing one 16-bit value
```

```nasm
mov bp, 0x9000      ; Set stack base (safe, away from BIOS)
mov sp, bp          ; Stack pointer = stack base (empty stack)

push 'A'            ; SP -= 2; memory[SP] = 'A'
push 'B'
push 'C'

pop bx              ; BL = 'C' (LIFO), SP += 2
```

**Important:** In 16-bit mode, `push` and `pop` work on 16-bit values only.

### Null-Terminated Strings
Strings end with a `0` byte — your print loop checks for it:
```nasm
my_string: db 'Hello', 0x0D, 0x0A, 0   ; text + CR + LF + null
```

### Memory Addressing & Labels
```nasm
[org 0x7C00]        ; Tell assembler code loads at 0x7C00
                    ; Without this, labels are wrong!

the_secret: db 'X'

; To print this character:
mov al, [the_secret]  ; Load byte AT the label's address
int 0x10
```

Without `[org 0x7C00]`, label addresses are relative to 0x0000, but BIOS
loads us to 0x7C00 — so you'd be reading from the wrong place.

### Functions via `call` / `ret`
```nasm
call my_function    ; Pushes return address, then jumps
; ... execution continues here after ret ...

my_function:
    pusha           ; Save all registers (good practice)
    ; ... do work ...
    popa            ; Restore registers
    ret             ; Pops return address, jumps back
```

### Control Structures
```nasm
; if (bx <= 4)  →  'A'
; else if (bx < 40)  →  'B'
; else  →  'C'

    cmp bx, 4
    jle branch_a        ; jump if bx <= 4
    cmp bx, 40
    jl  branch_b        ; jump if bx < 40
    ; falls through to branch_c

branch_a: mov al, 'A'
          jmp done
branch_b: mov al, 'B'
          jmp done
branch_c: mov al, 'C'
done:
```

### Jump Instructions (after `cmp x, y`)
| Instruction | Meaning           |
|-------------|-------------------|
| `je`        | x == y            |
| `jne`       | x != y            |
| `jl`        | x < y (signed)    |
| `jle`       | x <= y (signed)   |
| `jg`        | x > y (signed)    |
| `jge`       | x >= y (signed)   |
| `jc`        | Carry flag set    |
| `jnc`       | No carry          |

### Disk Reading (CHS Addressing)
Hard disks use **Cylinder-Head-Sector** addressing:
- **Cylinder** — which track (distance from disk edge)
- **Head** — which surface of which platter
- **Sector** — segment of the track (1-based, 512 bytes each)

```nasm
mov ah, 0x02        ; BIOS: Read sectors
mov al, 5           ; Read 5 sectors
mov ch, 0           ; Cylinder 0
mov cl, 2           ; Start at sector 2 (sector 1 = boot sector)
mov dh, 0           ; Head 0
mov dl, 0x00        ; Drive 0 (floppy)
mov bx, 0x9000      ; Destination buffer offset
int 0x13
jc  disk_error      ; Carry flag = error
```

### Segment Registers
In real mode, physical address = `(segment × 16) + offset`:
```nasm
mov ax, 0x07C0      ; Want to access memory at 0x7C00
mov ds, ax          ; Can't set DS directly with literal!
                    ; Must go through a general register
; Now [my_label] = DS*16 + offset_of_label = 0x7C00 + offset ✓
```

## Files in This Chapter
| File | Purpose |
|------|---------|
| `hello_bios.asm` | Print char-by-char using BIOS |
| `hello_string.asm` | Use string function + stack + control flow |
| `print/print_string.asm` | Reusable null-terminated string printer |
| `print/print_hex.asm` | Print 16-bit value as hex |
| `disk/disk_load.asm` | Reusable disk sector loader |
| `disk_read_demo.asm` | Full demo: load extra sectors, verify content |

## Build & Run
```bash
# Hello BIOS
nasm hello_bios.asm -f bin -o hello_bios.bin
qemu-system-x86_64 -fda hello_bios.bin

# Hello String (with functions)
nasm hello_string.asm -f bin -o hello_string.bin
qemu-system-x86_64 -fda hello_string.bin

# Disk read demo
nasm disk_read_demo.asm -f bin -o disk_read_demo.bin
qemu-system-x86_64 -fda disk_read_demo.bin
# Expected output:
#   Disk Read Demo
#   Sector 1 word: 0xDADA
#   0xFACE
#   Done!
```

## Common Mistakes
1. **Forgetting `[org 0x7C00]`** → Labels have wrong addresses → garbage output.
2. **Not saving registers** in functions → Caller's registers corrupted.
3. **Wrong segment** → Use `[org 0x7C00]` or manually add `0x7C00` to labels.
4. **1-based sectors** → `cl = 1` is the boot sector; start reading from `cl = 2`.
5. **Stack direction** → Stack grows DOWN; `push` decrements SP.
