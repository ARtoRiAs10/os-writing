; ============================================================
; ch04-protected-mode/protected_mode_demo.asm
; Full demo: start in 16-bit real mode, switch to 32-bit PM.
;
; FLOW:
;   1. Boot sector loads at 0x7C00 in 16-bit real mode
;   2. Print "Started in 16-bit Real Mode" via BIOS
;   3. Call switch_to_pm (no return)
;   4. In 32-bit PM: print "Successfully in 32-bit Protected Mode"
;      directly to video memory (no BIOS)
;
; ASSEMBLE:  nasm protected_mode_demo.asm -f bin -o pm_demo.bin
; RUN:       qemu-system-x86_64 -fda pm_demo.bin
; ============================================================

[org 0x7C00]
[bits 16]

start:
    xor ax, ax
    mov ds, ax
    mov es, ax
    ; Set up 16-bit stack
    mov bp, 0x9000
    mov sp, bp

    ; Announce we're in real mode
    mov bx, MSG_REAL_MODE
    call print_string

    ; Switch to protected mode — this does NOT return
    call switch_to_pm

    jmp $               ; Safety: should never reach here

; ---- Include 16-bit routines ----
%include "../ch03-boot-sector/print/print_string.asm"
%include "gdt/gdt.asm"
%include "print_pm/print_string_pm.asm"
%include "switch_to_pm.asm"

; ---- 32-bit entry point (called by switch_to_pm) ----
[bits 32]

BEGIN_PM:
    ; Clear the screen (write spaces everywhere)
    mov edi, 0xB8000
    mov ecx, 80 * 25    ; 80 columns × 25 rows = 2000 cells
    mov ax,  0x0F20     ; Attribute 0x0F (white on black) + space (0x20)
    rep stosw           ; Store AX at [EDI], EDI += 2, ECX--

    ; Print success message at top-left
    mov ebx, MSG_PROT_MODE
    call print_string_pm

    ; Hang
    jmp $

; ---- Data ----
MSG_REAL_MODE:
    db 'Started in 16-bit Real Mode. Switching to 32-bit PM...', 0x0D, 0x0A, 0
MSG_PROT_MODE:
    db 'Successfully landed in 32-bit Protected Mode!', 0x0A, 0
MSG_PM_LINE2:
    db 'BIOS is gone. Writing directly to video memory.', 0x0A, 0

; ---- Boot sector padding ----
times 510 - ($ - $$) db 0
dw 0xAA55
