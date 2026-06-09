; ============================================================
; final-os/kernel/kernel_entry.asm
; Assembly trampoline: jumps straight to kernel_main() in C
; ============================================================
[bits 32]
[extern kernel_main]

call kernel_main
jmp $
