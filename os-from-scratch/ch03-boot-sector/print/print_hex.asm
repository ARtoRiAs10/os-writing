; ============================================================
; ch03-boot-sector/print/print_hex.asm
; Prints a 16-bit value in DX as a hex string "0xXXXX"
;
; USAGE:
;   mov dx, 0x1FB6      ; Value to print
;   call print_hex
;
; HOW IT WORKS:
;   - We have a template string "0x0000" in memory.
;   - We iterate over each of the 4 hex digits in DX.
;   - For each nibble (4 bits), we compute the ASCII character.
;   - We patch the template string, then call print_string.
;
; DEPENDS ON: print_string.asm
; INCLUDE with: %include "print/print_hex.asm"
; ============================================================

print_hex:
    pusha

    ; Template string we will overwrite in-place
    ; HEX_OUT is defined below as "0x0000" + null terminator
    mov cx, 0           ; Loop counter (0..3 for 4 hex digits)

.hex_loop:
    cmp cx, 4
    je  .print_it       ; Printed all 4 digits → go print the string

    ; Extract the lowest nibble (4 bits) of DX
    mov ax, dx
    and ax, 0x000F      ; Mask to lowest nibble

    ; Convert nibble value (0-15) to ASCII character
    add ax, 0x30        ; '0' = 0x30 → digits 0-9 become '0'-'9'
    cmp ax, 0x39        ; Is it beyond '9'?
    jle .is_digit
    add ax, 7           ; 0x41 - 0x3A = 7 → makes 10-15 into 'A'-'F'

.is_digit:
    ; Patch the correct position in HEX_OUT
    ; Digits go right-to-left: position 5 (units), 4, 3, 2
    ; HEX_OUT = "0x0000\0" → indices: 0='0', 1='x', 2-5 = hex digits
    mov bx, HEX_OUT
    add bx, 5           ; Point to last hex digit position
    sub bx, cx          ; Move left by loop counter
    mov [bx], al        ; Write ASCII character into template

    ror dx, 4           ; Rotate DX right by 4 bits (bring next nibble to bottom)
    add cx, 1
    jmp .hex_loop

.print_it:
    mov bx, HEX_OUT
    call print_string

    popa
    ret

; ---- Data ----
HEX_OUT:
    db '0', 'x', '0', '0', '0', '0', 0   ; Template: "0x0000\0"
