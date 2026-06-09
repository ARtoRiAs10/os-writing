; ============================================================
; ch04-protected-mode/switch_to_pm.asm
; Switches the CPU from 16-bit Real Mode to 32-bit Protected Mode.
;
; STEPS:
;   1. Disable interrupts (old BIOS ISRs are invalid in PM)
;   2. Load the GDT descriptor with `lgdt`
;   3. Set bit 0 of CR0 (the Protection Enable bit)
;   4. Far jump to flush the CPU pipeline and load CS
;   5. Update all segment registers to our data segment
;   6. Set up a new stack in protected mode
;   7. Jump to BEGIN_PM (your 32-bit entry point)
;
; PREREQUISITES: gdt.asm must be included before this file.
; CALLER must define BEGIN_PM label in [bits 32] section.
;
; INCLUDE with: %include "switch_to_pm.asm"
; ============================================================

[bits 16]

switch_to_pm:
    ; Step 1: Disable interrupts.
    ; BIOS set up an Interrupt Vector Table (IVT) for 16-bit mode.
    ; In protected mode, interrupts use the IDT — which we haven't set up yet.
    ; If an interrupt fires now, the CPU would crash.
    cli

    ; Step 2: Load our Global Descriptor Table.
    ; This tells the CPU where our segment descriptors are.
    lgdt [gdt_descriptor]

    ; Step 3: Set Protection Enable (PE) bit in Control Register 0.
    ; We can't write to CR0 directly — must go via a general register.
    mov eax, cr0
    or  eax, 0x1        ; Set bit 0 (Protection Enable)
    mov cr0, eax

    ; Step 4: Far jump to flush the CPU pipeline.
    ; After setting PE, the CPU is technically in protected mode,
    ; but its instruction pipeline may still have 16-bit instructions queued.
    ; A far jump forces a pipeline flush AND updates CS register.
    ; CODE_SEG is our code segment selector (offset into GDT = 0x08).
    jmp CODE_SEG:init_pm

; ---- From here: 32-bit protected mode ----
[bits 32]

init_pm:
    ; Step 5: Update all segment registers.
    ; In real mode these held segment base values. In protected mode they
    ; hold GDT selector offsets. CS was updated by the far jump above.
    mov ax, DATA_SEG    ; DATA_SEG = 0x10 (our data descriptor)
    mov ds, ax
    mov ss, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    ; Step 6: Set up a new 32-bit stack.
    ; Place it at 0x90000 — high enough to be safe, well below video memory.
    mov ebp, 0x90000
    mov esp, ebp

    ; Step 7: Call the 32-bit entry point.
    ; BEGIN_PM must be defined in the file that includes this one.
    call BEGIN_PM

    ; We should never return here, but hang just in case.
    jmp $
