; ============================================================
; ch02-boot-process/boot_sector_raw.asm
; Minimal valid boot sector - the very first program that runs
; on a bare x86 machine.
;
; HOW IT WORKS:
;   - BIOS loads the first 512-byte sector of the boot disk
;     into memory at physical address 0x7C00.
;   - BIOS checks bytes 511-512 for the magic number 0xAA55.
;   - If found, BIOS jumps to 0x7C00 and execution begins.
;
; ASSEMBLE:  nasm boot_sector_raw.asm -f bin -o boot_sector_raw.bin
; RUN:       qemu-system-x86_64 -fda boot_sector_raw.bin
; ============================================================

loop:
    jmp loop                        ; Infinite loop - CPU halts here.
                                    ; Without this, CPU would execute
                                    ; whatever random bytes come next.

; Pad the remaining space with zeros up to byte 510.
; '$ - $$' = current address minus start of section = bytes used so far.
times 510 - ($ - $$) db 0

; Magic number at bytes 511-512 (little-endian: 0x55 then 0xAA).
; BIOS looks for exactly this pattern to identify a bootable sector.
dw 0xAA55
