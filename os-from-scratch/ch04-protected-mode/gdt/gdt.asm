; ============================================================
; ch04-protected-mode/gdt/gdt.asm
; Global Descriptor Table (GDT) for 32-bit Protected Mode.
;
; The GDT tells the CPU about memory segments in protected mode.
; We use the "basic flat model":
;   - Null descriptor  (required, must be first)
;   - Code segment     (base=0, limit=4GB, executable)
;   - Data segment     (base=0, limit=4GB, read/write)
;
; Both code and data segments cover the full 4 GB address space.
; This simplifies things: any address is valid in either segment.
;
; SEGMENT DESCRIPTOR FORMAT (8 bytes each):
;   Bytes 0-1:  Limit bits  0-15
;   Bytes 2-3:  Base  bits  0-15
;   Byte  4:    Base  bits 16-23
;   Byte  5:    Access byte (present, privilege, type flags)
;   Byte  6:    Flags (high nibble) + Limit bits 16-19 (low nibble)
;   Byte  7:    Base  bits 24-31
;
; INCLUDE with: %include "gdt/gdt.asm"
; ============================================================

; ---- GDT Structure ----
gdt_start:

gdt_null:               ; REQUIRED: First entry must be all zeros.
    dd 0x0              ; 4 bytes of zeros
    dd 0x0              ; 4 more bytes of zeros

; ---- Code Segment Descriptor ----
; Base = 0x00000000, Limit = 0xFFFFF (with granularity × 4KB = 4GB)
gdt_code:
    dw 0xFFFF           ; Limit bits 0-15:   0xFFFF
    dw 0x0000           ; Base  bits 0-15:   0x0000
    db 0x00             ; Base  bits 16-23:  0x00
    db 10011010b        ; Access byte:
                        ;   Bit 7: Present = 1 (segment exists in memory)
                        ;   Bit 6-5: Privilege = 00 (ring 0 = highest)
                        ;   Bit 4: Descriptor type = 1 (code/data, not system)
                        ;   Bit 3: Executable = 1 (this is a CODE segment)
                        ;   Bit 2: Conforming = 0 (lower-privilege can't call us)
                        ;   Bit 1: Readable = 1 (code can be read, not just exec)
                        ;   Bit 0: Accessed = 0 (CPU sets this on access)
    db 11001111b        ; Flags + Limit bits 16-19:
                        ;   Bit 7: Granularity = 1 (limit unit = 4KB pages)
                        ;   Bit 6: 32-bit = 1 (32-bit protected mode segment)
                        ;   Bit 5: 64-bit = 0 (not a 64-bit segment)
                        ;   Bit 4: AVL = 0 (available for OS use, we don't use)
                        ;   Bits 3-0: Limit bits 16-19 = 0xF
    db 0x00             ; Base bits 24-31: 0x00

; ---- Data Segment Descriptor ----
; Same as code segment except access byte differs (not executable, writable)
gdt_data:
    dw 0xFFFF           ; Limit bits 0-15
    dw 0x0000           ; Base bits 0-15
    db 0x00             ; Base bits 16-23
    db 10010010b        ; Access byte:
                        ;   Bit 7: Present = 1
                        ;   Bit 6-5: Privilege = 00 (ring 0)
                        ;   Bit 4: Type = 1 (code/data)
                        ;   Bit 3: Executable = 0 (DATA segment, not executable)
                        ;   Bit 2: Direction = 0 (grows up)
                        ;   Bit 1: Writable = 1 (data segment can be written)
                        ;   Bit 0: Accessed = 0
    db 11001111b        ; Same flags as code segment
    db 0x00

gdt_end:

; ---- GDT Descriptor ----
; This 6-byte structure is what we pass to the `lgdt` instruction.
; It tells the CPU: "here's where the GDT is and how big it is."
gdt_descriptor:
    dw gdt_end - gdt_start - 1     ; GDT size - 1 (hardware requires -1)
    dd gdt_start                   ; 32-bit address of GDT

; ---- Segment Selector Constants ----
; In protected mode, segment registers hold OFFSETS into the GDT (not addresses).
; Null = 0x00, Code = 0x08, Data = 0x10 (each descriptor is 8 bytes)
CODE_SEG equ gdt_code - gdt_start  ; = 0x08
DATA_SEG equ gdt_data - gdt_start  ; = 0x10
