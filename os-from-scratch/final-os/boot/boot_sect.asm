; ============================================================
; final-os/boot/boot_sect.asm
; Production boot sector for SimpleOS
;
; FLOW:
;   16-bit Real Mode:
;     1. Save boot drive
;     2. Set up stack
;     3. Print startup banner
;     4. Load kernel (64 sectors) to 0x1000
;     5. Switch to 32-bit Protected Mode
;   32-bit Protected Mode:
;     6. Clear screen
;     7. Print PM confirmation
;     8. Jump to kernel at 0x1000
;
; ASSEMBLE: nasm boot_sect.asm -f bin -o boot_sect.bin
; ============================================================

[org 0x7C00]
[bits 16]

KERNEL_OFFSET equ 0x1000

start:
    xor ax, ax          ; DS=ES=0: SeaBIOS/QEMU may enter with garbage here,
    mov ds, ax          ; and every string/disk access below relies on it.
    mov es, ax
    mov [BOOT_DRIVE], dl
    mov bp, 0x9000
    mov sp, bp
    mov bx, MSG_BOOT
    call print_string
    call load_kernel
    call switch_to_pm
    jmp $

[bits 16]
load_kernel:
    mov bx, MSG_LOAD
    call print_string
    mov bx, KERNEL_OFFSET
    mov dh, 53  ; sectors to load (loop loader handles track crossings)
    mov dl, [BOOT_DRIVE]
    call disk_load
    ret

%include "include/print_string.asm"
%include "include/disk_load.asm"
%include "include/gdt.asm"
%include "include/print_string_pm.asm"
%include "include/switch_to_pm.asm"

[bits 32]
BEGIN_PM:
    ; Clear screen before handing off to kernel
    mov edi, 0xB8000
    mov ecx, 80*25
    mov ax, 0x0720     ; space + light grey attribute
    rep stosw

    mov ebx, MSG_PM
    call print_string_pm

    call KERNEL_OFFSET
    jmp $

BOOT_DRIVE: db 0
MSG_BOOT:   db 'SimpleOS Bootloader v1.0', 0x0D, 0x0A, 0
MSG_LOAD:   db 'Loading kernel...', 0x0D, 0x0A, 0
MSG_PM:     db 'Protected Mode OK. Starting kernel...', 0x0A, 0

times 510 - ($ - $$) db 0
dw 0xAA55
