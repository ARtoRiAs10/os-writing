; ============================================================
; disk_load.asm — sector-at-a-time loader (geometry-safe)
;
; Loads DH sectors from drive DL into ES:BX using BIOS INT 0x13,
; one sector per call, walking CHS geometry (2 heads, 18 sectors/track,
; the QEMU floppy geometry). The previous single multi-sector read
; silently truncated kernels larger than one track / the hardcoded
; count, so final-os (49 sectors) never booted.
;
; PARAMETERS (set before calling):
;   DH = number of sectors to read, DL = drive, ES:BX = destination
; ============================================================

disk_load:
    pusha
    mov [boot_drive], dl  ; save drive in memory (BX is the dest pointer - never borrow BL!)
    mov bp, dx
    shr bp, 8           ; BP = sector count (was DH)
    mov ch, 0           ; cylinder 0
    mov dh, 0           ; head 0
    mov cl, 2           ; sector 2 (sector 1 = boot sector)
.read_one:
    mov ah, 0x02
    mov al, 1           ; one sector
    mov dl, [boot_drive]
    int 0x13
    jc .disk_error
    add bx, 512         ; advance destination (kernels here are < 60 KB, ES:BX stays in-segment)
    inc cl
    cmp cl, 19          ; 18 sectors per track
    jne .next
    mov cl, 1
    inc dh
    cmp dh, 2
    jne .next
    mov dh, 0
    inc ch
.next:
    dec bp
    jnz .read_one
    popa
    ret

.disk_error:
    mov bx, DISK_ERROR_MSG
    call print_string
    jmp $               ; Hang on disk error

; ---- Data ----
boot_drive:
    db 0
DISK_ERROR_MSG:
    db 'ERROR: Disk read failed!', 0x0D, 0x0A, 0
