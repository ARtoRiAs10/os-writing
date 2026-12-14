; ch07-processes/boot/boot_sect.asm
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
    mov bx, KERNEL_OFFSET
    mov dh, 29  ; sectors to load (loop loader handles track crossings)
    mov dl, [BOOT_DRIVE]
    call disk_load
    call switch_to_pm
    jmp $

%include "include/print_string.asm"
%include "include/disk_load.asm"
%include "include/gdt.asm"
%include "include/print_string_pm.asm"
%include "include/switch_to_pm.asm"

[bits 32]
BEGIN_PM:
    call KERNEL_OFFSET
    jmp $

BOOT_DRIVE: db 0
MSG_BOOT:   db 'Ch07 Processes Demo', 0x0D, 0x0A, 0

times 510 - ($ - $$) db 0
dw 0xAA55
