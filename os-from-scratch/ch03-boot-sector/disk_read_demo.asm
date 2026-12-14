; ============================================================
; ch03-boot-sector/disk_read_demo.asm
; Demonstrates reading additional sectors from disk into memory.
;
; WHAT IT DOES:
;   1. Saves the BIOS-provided boot drive number.
;   2. Loads 5 sectors after the boot sector to address 0x9000.
;   3. Prints the first word from the loaded data (should be 0xDADA).
;   4. Prints the first word from sector 2 (should be 0xFACE).
;
; The extra sectors at the bottom of this file contain the sentinel
; values 0xDADA and 0xFACE that prove the disk read worked.
;
; ASSEMBLE:  nasm disk_read_demo.asm -f bin -o disk_read_demo.bin
; RUN:       qemu-system-x86_64 -fda disk_read_demo.bin
; ============================================================

[org 0x7C00]
[bits 16]

start:
    xor ax, ax
    mov ds, ax
    mov es, ax
    ; Save boot drive (BIOS puts it in DL)
    mov [BOOT_DRIVE], dl

    ; Set up stack
    mov bp, 0x8000
    mov sp, bp

    ; Print startup message
    mov bx, MSG_START
    call print_string

    ; --- Load 5 sectors to 0x0000:0x9000 ---
    mov bx, 0x9000      ; Destination offset
    mov dh, 5           ; Number of sectors to read
    mov dl, [BOOT_DRIVE]
    call disk_load

    ; --- Print what we loaded ---
    ; First word at 0x9000 should be 0xDADA
    mov bx, MSG_LOADED
    call print_string

    mov dx, [0x9000]    ; Read first 16-bit word from loaded data
    call print_hex      ; Print it (should show "0xDADA")

    mov bx, MSG_NEWLINE
    call print_string

    ; First word of second sector (512 bytes in) should be 0xFACE
    mov dx, [0x9000 + 512]
    call print_hex      ; Should show "0xFACE"

    mov bx, MSG_NEWLINE
    call print_string

    mov bx, MSG_DONE
    call print_string

    jmp $

; ---- Include helpers ----
%include "print/print_string.asm"
%include "print/print_hex.asm"
%include "disk/disk_load.asm"

; ---- Data ----
BOOT_DRIVE: db 0
MSG_START:  db 'Disk Read Demo', 0x0D, 0x0A, 0
MSG_LOADED: db 'Sector 1 word: ', 0
MSG_NEWLINE:db 0x0D, 0x0A, 0
MSG_DONE:   db 'Done!', 0x0D, 0x0A, 0

; ---- Boot sector padding ----
times 510 - ($ - $$) db 0
dw 0xAA55

; ---- Extra sectors with sentinel data ----
; Sector 2: fill with 0xDADA (256 × 0xDADA = 512 bytes)
times 256 dw 0xDADA

; Sector 3: fill with 0xFACE
times 256 dw 0xFACE

; Sectors 4-6: zeros (pad to ensure we have 5 readable sectors)
times 256 * 3 dw 0x0000
