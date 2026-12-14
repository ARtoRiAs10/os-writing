; ============================================================
; ch03-boot-sector/disk/disk_load.asm
; Loads DH sectors from drive DL into ES:BX using BIOS INT 0x13.
;
; PARAMETERS (set before calling):
;   DH = number of sectors to read
;   DL = drive number (BIOS stores boot drive in DL automatically)
;   ES:BX = destination address in memory
;
; BIOS INT 0x13 / AH=0x02 = Read Sectors
;   AL = sectors to read
;   CH = cylinder number
;   CL = sector number (1-based)
;   DH = head number
;   DL = drive number
;   ES:BX = buffer address
;
; INCLUDE with: %include "disk/disk_load.asm"
; ============================================================

disk_load:
    pusha

    push dx             ; Remember how many sectors were requested (DH)

    mov ah, 0x02        ; BIOS: Read sectors function
    mov al, dh          ; Number of sectors to read
    mov ch, 0x00        ; Cylinder 0 (first track)
    mov dh, 0x00        ; Head 0
    mov cl, 0x02        ; Start from sector 2 (sector 1 = boot sector)
    ; DL already has drive number

    int 0x13            ; BIOS disk read interrupt

    jc .disk_error      ; CF (carry flag) set = error occurred

    pop dx              ; Restore requested sector count
    cmp dh, al          ; Did we read what we asked for?
    jne .sector_error   ; No → error

    popa
    ret

.disk_error:
    mov bx, DISK_ERROR_MSG
    call print_string
    jmp $               ; Hang on disk error

.sector_error:
    mov bx, SECTOR_ERROR_MSG
    call print_string
    jmp $

; ---- Data ----
DISK_ERROR_MSG:
    db 'ERROR: Disk read failed!', 0x0D, 0x0A, 0
SECTOR_ERROR_MSG:
    db 'ERROR: Wrong number of sectors read!', 0x0D, 0x0A, 0
