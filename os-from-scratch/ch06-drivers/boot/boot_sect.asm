; ch06-drivers/boot/boot_sect.asm
; Boot sector for chapter 6 driver demos
[org 0x7C00]
[bits 16]

KERNEL_OFFSET equ 0x1000

start:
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
    mov dh, 31
    mov dl, [BOOT_DRIVE]
    call disk_load
    ret

%include "../../ch03-boot-sector/print/print_string.asm"
%include "../../ch03-boot-sector/disk/disk_load.asm"
%include "../../ch04-protected-mode/gdt/gdt.asm"
%include "../../ch04-protected-mode/print_pm/print_string_pm.asm"
%include "../../ch04-protected-mode/switch_to_pm.asm"

[bits 32]
BEGIN_PM:
    call KERNEL_OFFSET
    jmp $

BOOT_DRIVE: db 0
MSG_BOOT:   db 'Ch06 Drivers Demo', 0x0D, 0x0A, 0

times 510 - ($ - $$) db 0
dw 0xAA55
