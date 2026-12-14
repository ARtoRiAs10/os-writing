; ============================================================
; ch03-boot-sector/hello_string.asm
; Demonstrates: strings, functions, stack, control structures.
;
; This is the "Hello World" boot sector that uses a proper
; string-printing subroutine rather than character-by-character.
;
; ASSEMBLE:  nasm hello_string.asm -f bin -o hello_string.bin
; RUN:       qemu-system-x86_64 -fda hello_string.bin
; ============================================================

[org 0x7C00]            ; Code is loaded at 0x7C00 by BIOS
[bits 16]

start:
    xor ax, ax
    mov ds, ax
    mov es, ax
    ; --- Stack setup ---
    ; Place stack safely at 0x9000, well above our code and BIOS areas.
    ; The stack grows DOWNWARD, so setting bp=sp=0x9000 leaves plenty of room.
    mov bp, 0x9000
    mov sp, bp

    ; --- Print greeting ---
    mov bx, MSG_HELLO
    call print_string

    ; --- Demonstrate stack usage ---
    push 'A'            ; Push ASCII values onto the stack
    push 'B'
    push 'C'

    ; Pop and print them (LIFO: C, B, A)
    pop  bx             ; Pop 16-bit value (only BL is our char)
    mov  al, bl
    mov  ah, 0x0E
    int  0x10           ; Prints 'C'

    pop  bx
    mov  al, bl
    int  0x10           ; Prints 'B'

    pop  bx
    mov  al, bl
    int  0x10           ; Prints 'A'

    ; Newline
    mov bx, MSG_NEWLINE
    call print_string

    ; --- Control structure demo ---
    mov bx, 30          ; Test value

    cmp bx, 4
    jle .branch_a       ; if bx <= 4
    cmp bx, 40
    jl  .branch_b       ; else if bx < 40

.branch_c:
    mov bx, MSG_BRANCH_C
    jmp .branch_done

.branch_a:
    mov bx, MSG_BRANCH_A
    jmp .branch_done

.branch_b:
    mov bx, MSG_BRANCH_B

.branch_done:
    call print_string

    jmp $               ; Hang

; ---- Include subroutines ----
%include "print/print_string.asm"

; ---- Data ----
MSG_HELLO:   db 'Hello, OS World!', 0x0D, 0x0A, 0
MSG_NEWLINE: db 0x0D, 0x0A, 0
MSG_BRANCH_A: db 'Branch A (bx <= 4)', 0x0D, 0x0A, 0
MSG_BRANCH_B: db 'Branch B (4 < bx < 40)', 0x0D, 0x0A, 0
MSG_BRANCH_C: db 'Branch C (bx >= 40)', 0x0D, 0x0A, 0

; ---- Padding and boot signature ----
times 510 - ($ - $$) db 0
dw 0xAA55
