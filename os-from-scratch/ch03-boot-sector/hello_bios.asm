; ============================================================
; ch03-boot-sector/hello_bios.asm
; Prints "Hello, OS World!" using BIOS interrupt 0x10.
;
; KEY CONCEPTS:
;   - BIOS Interrupt 0x10 (Video Services)
;   - CPU Registers (ax, ah, al, bx, etc.)
;   - 16-bit Real Mode
;   - The [org] directive
;
; BIOS INT 0x10 / AH=0x0E = Teletype output
;   AL = character to print
;   BH = page number (use 0)
;   BL = foreground colour (graphics mode only)
;
; ASSEMBLE:  nasm hello_bios.asm -f bin -o hello_bios.bin
; RUN:       qemu-system-x86_64 -fda hello_bios.bin
; ============================================================

[org 0x7C00]            ; Tell assembler our code starts at 0x7C00.
                        ; This makes label addresses absolute, so
                        ; string references work correctly.

[bits 16]               ; We are in 16-bit real mode.

start:
    xor ax, ax
    mov ds, ax
    mov es, ax
    ; Set up a small stack above our boot sector.
    ; 0x9000 is safely away from BIOS and our code.
    mov bp, 0x9000
    mov sp, bp

    ; Set BIOS teletype mode
    mov ah, 0x0E        ; Function: teletype output
    mov bh, 0x00        ; Page number 0

    ; Print each character individually
    mov al, 'H'
    int 0x10
    mov al, 'e'
    int 0x10
    mov al, 'l'
    int 0x10
    mov al, 'l'
    int 0x10
    mov al, 'o'
    int 0x10
    mov al, ','
    int 0x10
    mov al, ' '
    int 0x10
    mov al, 'O'
    int 0x10
    mov al, 'S'
    int 0x10
    mov al, ' '
    int 0x10
    mov al, 'W'
    int 0x10
    mov al, 'o'
    int 0x10
    mov al, 'r'
    int 0x10
    mov al, 'l'
    int 0x10
    mov al, 'd'
    int 0x10
    mov al, '!'
    int 0x10

    ; Print a newline (carriage return + line feed)
    mov al, 0x0D        ; Carriage return
    int 0x10
    mov al, 0x0A        ; Line feed
    int 0x10

    jmp $               ; Hang forever ($ = address of this instruction)

; Pad and magic number
times 510 - ($ - $$) db 0
dw 0xAA55
