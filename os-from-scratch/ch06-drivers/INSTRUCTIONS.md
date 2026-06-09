# Chapter 6 — Device Drivers & Filesystem

## Key Concepts

### Hardware I/O: Two Methods

#### 1. Memory-Mapped I/O (MMIO)
The device's registers appear at specific physical memory addresses. Writing to those addresses controls the hardware.
```c
// VGA text buffer — write here to update the display
char *vidmem = (char*) 0xB8000;
vidmem[0] = 'A';    // Display 'A' at top-left
vidmem[1] = 0x0F;   // White on black
```

#### 2. Port-Mapped I/O
Separate address space (not main memory). CPU uses special `IN`/`OUT` instructions.
```c
// Read keyboard scan code from port 0x60
unsigned char scan = port_byte_in(0x60);

// Send command to PIC
port_byte_out(0x20, 0x20);  // EOI
```

### Inline Assembly for Port I/O
C has no built-in I/O port instructions, so we embed assembly:
```c
unsigned char port_byte_in(unsigned short port) {
    unsigned char result;
    __asm__("in %%dx, %%al"
            : "=a" (result)   // output: AL register → 'result'
            : "d"  (port));   // input:  'port' → DX register
    return result;
}
// GCC constraint codes:
//   "a" = EAX/AX/AL    "b" = EBX    "c" = ECX    "d" = EDX
//   "=X" means output  "X" means input   "r" = any register
```

---

### The IDT (Interrupt Descriptor Table)

In protected mode, the IDT replaces the real-mode IVT:
- 256 entries (one per interrupt 0–255)
- Each entry = 8-byte **gate descriptor** pointing to an ISR
- Loaded with `lidt [idt_descriptor]`

```
INT 0–31:   CPU Exceptions (Divide by Zero, Page Fault, etc.)
INT 32–47:  Hardware IRQs (remapped from 8–15 by PIC init)
INT 48+:    Available for OS / software use
```

#### CPU Exception Numbers
| INT | Name | Cause |
|-----|------|-------|
| 0 | Divide by Zero | `DIV` / `IDIV` by 0 |
| 6 | Invalid Opcode | Bad instruction |
| 8 | Double Fault | Exception while handling exception |
| 13 | General Protection | Privilege violation |
| 14 | Page Fault | Invalid memory access |

#### ISR Stub Pattern (Assembly)
```nasm
isr0:
    cli
    push byte 0     ; Dummy error code (CPU doesn't push one for INT 0)
    push byte 0     ; Interrupt number
    jmp isr_common_stub

isr_common_stub:
    pusha           ; Save all general registers
    mov ax, 0x10    ; Load kernel data segment
    mov ds, ax
    push esp        ; Pass pointer to saved registers to C handler
    call isr_handler
    add  esp, 4
    popa
    add  esp, 8     ; Remove int_no + err_code
    iret            ; Restore EIP, CS, EFLAGS, ESP, SS
```

---

### PIC Remapping (8259)
By default, IRQ0–15 map to INT 8–15, overlapping CPU exceptions 8–15.
We must remap them:

```
Before: IRQ0 → INT 8  (conflicts with Double Fault!)
After:  IRQ0 → INT 32 (safe, above all exceptions)
        IRQ1 → INT 33 (keyboard)
        ...
        IRQ15 → INT 47
```

PIC remapping sequence:
```c
port_byte_out(0x20, 0x11);  // Init master PIC
port_byte_out(0xA0, 0x11);  // Init slave PIC
port_byte_out(0x21, 0x20);  // Master: remap to INT 32
port_byte_out(0xA1, 0x28);  // Slave:  remap to INT 40
// ... cascade and mode setup ...
```

After handling an IRQ, send EOI (End Of Interrupt):
```c
port_byte_out(0x20, 0x20);        // Always send to master
if (irq >= 8) port_byte_out(0xA0, 0x20);  // Also slave if IRQ8-15
```

---

### VGA Screen Driver

#### Screen Layout
```
0xB8000 ┌────────────────────────────────────────────┐ Row 0
        │ H  0F  e  0F  l  0F  l  0F  o  0F ...     │
0xB80A0 ├────────────────────────────────────────────┤ Row 1
        │ ...                                         │
0xB8F00 └────────────────────────────────────────────┘ Row 24
        Each cell = 2 bytes: [char][attr]
```

#### Hardware Cursor Control
```c
// Move cursor to row 5, col 10
int offset = (5 * 80 + 10);        // Character offset
port_byte_out(0x3D4, 14);          // Select high byte register
port_byte_out(0x3D5, offset >> 8); // Write high byte
port_byte_out(0x3D4, 15);          // Select low byte register
port_byte_out(0x3D5, offset & 0xFF); // Write low byte
```

#### Scrolling Algorithm
When cursor goes past row 24:
1. `memcpy(row[i-1], row[i], 160)` for i = 1..24
2. Clear row 24 (fill with spaces + attribute)
3. Set cursor to start of row 24

---

### Keyboard Driver

#### Scan Codes
PS/2 keyboard sends **scan codes** (not ASCII!) to port `0x60`:
- Key press: scan code `0x01`–`0x58`
- Key release: `scan_code | 0x80` (e.g., release 'A' = `0x9E`)

```
Key 'A' pressed  → scan code 0x1E → map to ASCII 'a'
Key 'A' released → scan code 0x9E → ignore (or clear shift state)
Shift pressed    → scan code 0x2A → set shift flag
```

#### Ring Buffer
```
head (write) ──►  [c][c][c][ ][ ][ ]  ◄── tail (read)
              circular, size 256
```
- Full when: `(head + 1) % SIZE == tail`
- Empty when: `head == tail`

---

### PIT Timer Driver

The 8253/8254 Programmable Interval Timer fires IRQ0 at a configurable rate:

```c
// Set timer to 100 Hz (fires every 10ms)
unsigned int divisor = 1193180 / 100;  // = 11931
port_byte_out(0x43, 0x36);             // Mode: square wave
port_byte_out(0x40, divisor & 0xFF);   // Low byte
port_byte_out(0x40, divisor >> 8);     // High byte

// IRQ0 handler increments tick_count each fire
```

---

### ATA Disk Driver (PIO Mode)

**LBA (Linear Block Addressing)** — simpler than CHS:
- Block 0 = sector 0 (MBR)
- Block 1 = sector 1, etc.
- Each block = 512 bytes

```c
// Read sector 0 (MBR) into buffer
unsigned short buf[256];
ata_read(0, 1, buf);   // LBA=0, count=1, dest=buf
```

ATA command sequence:
```
1. Wait for BSY=0 in status register
2. Write drive select + LBA high nibble to 0x1F6
3. Write sector count to 0x1F2
4. Write LBA bytes to 0x1F3, 0x1F4, 0x1F5
5. Write READ command (0x20) to 0x1F7
6. Wait for DRQ=1 (data ready)
7. Read 256 words (512 bytes) from 0x1F0
```

---

## Files in This Chapter
| File | Purpose |
|------|---------|
| `low_level.c/h` | Port I/O, memory copy, string utils |
| `screen/screen.c/h` | Full VGA text driver with cursor & scrolling |
| `interrupts.c/h` | IDT setup, PIC remapping, ISR/IRQ dispatch |
| `interrupts_asm.asm` | ISR/IRQ stubs in assembly |
| `keyboard/keyboard.c/h` | PS/2 keyboard with ring buffer |
| `timer.c/h` | PIT timer, tick counter |
| `disk/ata.c/h` | ATA PIO disk read/write |

## Build Order
```bash
nasm interrupts_asm.asm -f elf -o interrupts_asm.o
gcc -ffreestanding -m32 -c low_level.c      -o low_level.o
gcc -ffreestanding -m32 -c screen/screen.c  -o screen.o
gcc -ffreestanding -m32 -c interrupts.c     -o interrupts.o
gcc -ffreestanding -m32 -c keyboard/keyboard.c -o keyboard.o
gcc -ffreestanding -m32 -c timer.c          -o timer.o
gcc -ffreestanding -m32 -c disk/ata.c       -o ata.o
```

## Initialisation Order in `main()`
```c
void main(void) {
    clear_screen();       // 1. Screen first — need it for debug output
    init_idt();           // 2. IDT + PIC remapping (enables interrupts)
    init_timer(1000);     // 3. Timer (needs IDT ready)
    init_keyboard();      // 4. Keyboard (needs IDT ready)
    init_ata();           // 5. Disk
    // ... rest of OS
}
```

## Common Mistakes
1. **Forgetting EOI** → After IRQ handler, PIC stops sending that IRQ forever.
2. **Not remapping PIC** → IRQ0 fires INT 8 = Double Fault handler → crash loop.
3. **`sti` before IDT** → Interrupt fires before IDT is set up → triple fault.
4. **Wrong screen offset** → `2 * (row * 80 + col)` not `row * 80 + col`.
5. **Stack corruption in ISR** → Must save/restore ALL registers including segment regs.
