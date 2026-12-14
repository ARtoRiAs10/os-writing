; ============================================================
; ch03-boot-sector/print/print_string.asm
; Reusable null-terminated string printing routine.
;
; USAGE:
;   mov bx, my_string   ; BX = address of string to print
;   call print_string
;
; CONVENTION:
;   - Strings must be null-terminated (last byte = 0)
;   - BX is used as the parameter (pointer to string)
;   - All registers preserved via pusha/popa
;
; INCLUDE in other files with:
;   %include "print/print_string.asm"
; ============================================================

print_string:
    pusha               ; Save all registers — polite function behaviour

    mov si, bx          ; SI = string pointer (BX must stay free: BH is int10 page!)
    mov ah, 0x0E        ; BIOS teletype function
    mov bh, 0x00        ; Video page 0

.loop:
    lodsb               ; AL = [SI], SI++
    cmp al, 0           ; Is it the null terminator?
    je  .done           ; Yes → stop printing

    int 0x10            ; Print the character in AL

    jmp .loop

.done:
    popa                ; Restore all registers
    ret                 ; Return to caller
                 ; Return to caller
