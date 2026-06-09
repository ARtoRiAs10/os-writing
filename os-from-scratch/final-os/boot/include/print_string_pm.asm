; ============================================================
; ch04-protected-mode/print_pm/print_string_pm.asm
; Prints a null-terminated string in 32-bit Protected Mode.
;
; In PM we CANNOT use BIOS — it's 16-bit and inaccessible.
; Instead, we write directly to Video Memory at 0xB8000.
;
; VIDEO MEMORY LAYOUT (VGA text mode, 80×25):
;   Each character cell = 2 bytes:
;     Byte 0: ASCII character code
;     Byte 1: Attribute byte (colour)
;       High nibble = background colour
;       Low  nibble = foreground colour
;   Colours: 0=Black, 1=Blue, 2=Green, 3=Cyan, 4=Red,
;            5=Magenta, 6=Brown, 7=White, 8-15=bright variants
;
;   Address of column C, row R:
;     0xB8000 + 2 * (R * 80 + C)
;
; USAGE:
;   mov ebx, my_string     ; EBX = pointer to string
;   call print_string_pm
;
; DEPENDS ON: Nothing (no BIOS, no other includes needed)
; INCLUDE with: %include "print_pm/print_string_pm.asm"
; ============================================================

[bits 32]

; Colour attribute: white text on black background
WHITE_ON_BLACK equ 0x0F

print_string_pm:
    pusha

    mov edx, 0xB8000    ; Start of VGA text buffer

.loop:
    mov al, [ebx]       ; Load character byte
    mov ah, WHITE_ON_BLACK  ; Load attribute byte

    cmp al, 0           ; Null terminator?
    je  .done

    ; Handle newline character (0x0A)
    cmp al, 0x0A
    je  .newline

    ; Handle carriage return (0x0D) — just skip it
    cmp al, 0x0D
    je  .skip

    mov [edx], ax       ; Write char + attribute to video memory
    add edx, 2          ; Next character cell (2 bytes per cell)
    jmp .next

.newline:
    ; Move to start of next line.
    ; Calculate: new_offset = (current_offset / 160 + 1) * 160
    ; 160 = 80 columns × 2 bytes per cell
    mov eax, edx
    sub eax, 0xB8000    ; EAX = current byte offset from video start
    xor edx, edx        ; Clear EDX for division
    mov ecx, 160        ; 80 cols × 2 bytes
    div ecx             ; EAX = row number, EDX = col offset
    inc eax             ; Move to next row
    mul ecx             ; EAX = byte offset of start of new row
    add eax, 0xB8000    ; Convert back to absolute address
    mov edx, eax
    jmp .next

.skip:
    ; Skip carriage return
    jmp .next

.next:
    add ebx, 1          ; Next character in string
    jmp .loop

.done:
    popa
    ret
