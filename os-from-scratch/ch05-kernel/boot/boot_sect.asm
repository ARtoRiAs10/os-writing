; ============================================================
; ch05-kernel/boot/boot_sect.asm
; Boot sector that loads and executes a C kernel.
;
; FLOW:
;   1. Real mode: set up stack, print message
;   2. Load 15 sectors from disk into memory at KERNEL_OFFSET
;   3. Switch to 32-bit protected mode
;   4. Jump to KERNEL_OFFSET where kernel_entry.asm takes over
;   5. kernel_entry.asm calls main() in our C kernel
;
; KERNEL_OFFSET = 0x1000
;   The kernel binary is compiled with -Ttext 0x1000, so the linker
;   offsets all addresses from 0x1000. We load it there to match.
;
; ASSEMBLE: nasm boot_sect.asm -f bin -o boot_sect.bin
; ============================================================

[org 0x7C00]
[bits 16]

KERNEL_OFFSET equ 0x1000   ; Address where kernel will be loaded

start:
    xor ax, ax          ; DS=ES=0: SeaBIOS/QEMU may enter with garbage here,
    mov ds, ax          ; and every string/disk access below relies on it.
    mov es, ax
    ; Save boot drive (BIOS passes this in DL)
    mov [BOOT_DRIVE], dl

    ; Set up stack in a safe area
    mov bp, 0x9000
    mov sp, bp

    mov bx, MSG_REAL_MODE
    call print_string

    ; --- Load kernel from disk ---
    call load_kernel

    ; --- Switch to 32-bit PM (no return) ---
    call switch_to_pm

    jmp $   ; Safety net

; ---- Load kernel from disk ----
[bits 16]
load_kernel:
    mov bx, MSG_LOADING
    call print_string

    mov bx, KERNEL_OFFSET   ; Load destination: 0x1000
    mov dh, 15              ; Load 15 sectors (7.5 KB — plenty for our kernel)
    mov dl, [BOOT_DRIVE]
    call disk_load

    mov bx, MSG_LOADED
    call print_string
    ret

; ---- Include helpers ----
%include "include/print_string.asm"
%include "include/disk_load.asm"
%include "include/gdt.asm"
%include "include/print_string_pm.asm"
%include "include/switch_to_pm.asm"

; ---- 32-bit protected mode entry ----
[bits 32]

BEGIN_PM:
    mov ebx, MSG_PROT_MODE
    call print_string_pm

    ; Jump to our kernel code!
    call KERNEL_OFFSET

    jmp $   ; Hang if kernel ever returns

; ---- Data ----
BOOT_DRIVE:   db 0
MSG_REAL_MODE: db 'Booting... (16-bit Real Mode)', 0x0D, 0x0A, 0
MSG_LOADING:   db 'Loading kernel from disk...', 0x0D, 0x0A, 0
MSG_LOADED:    db 'Kernel loaded. Switching to 32-bit PM.', 0x0D, 0x0A, 0
MSG_PROT_MODE: db 'In 32-bit Protected Mode. Jumping to kernel...', 0x0A, 0

; ---- Boot sector padding ----
times 510 - ($ - $$) db 0
dw 0xAA55
