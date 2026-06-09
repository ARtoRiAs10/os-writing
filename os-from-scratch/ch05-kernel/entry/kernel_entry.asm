; ============================================================
; ch05-kernel/entry/kernel_entry.asm
; Assembly trampoline: first code that runs in 32-bit PM,
; then calls the C kernel's main() function.
;
; WHY THIS EXISTS:
;   The C compiler decides where to place functions in the output.
;   If we jump blindly to the first byte of kernel.bin, we might
;   land in the middle of some_helper_function() instead of main().
;
;   This tiny assembly file is always placed FIRST in the kernel binary.
;   It does one job: call main(). That way, the linker ensures main()
;   is called regardless of where the compiler puts it.
;
; BUILD:
;   nasm kernel_entry.asm -f elf -o kernel_entry.o
;   (note: -f elf, not -f bin — we need the object file for linking)
; ============================================================

[bits 32]               ; We arrive here already in 32-bit protected mode.

[extern main]           ; Declare that 'main' is defined in another object file.
                        ; The linker will resolve this to the correct address.

call main               ; Call the C kernel entry function.
                        ; If main() returns (it shouldn't), fall through to hang.

jmp $                   ; Hang forever. Should never reach here.
