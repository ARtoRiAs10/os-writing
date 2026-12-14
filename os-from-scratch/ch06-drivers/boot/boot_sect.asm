; ch06-drivers/boot/boot_sect.asm
; Boot sector for chapter 6 driver demos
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
    mov bx, KERNEL_OFFSET
    mov dh, 45  ; sectors to load (loop loader handles track crossings)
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
    call KERNEL_OFFSET
    jmp $

BOOT_DRIVE: db 0
MSG_BOOT:   db 'Ch06 Drivers Demo', 0x0D, 0x0A, 0

times 510 - ($ - $$) db 0
dw 0xAA55
