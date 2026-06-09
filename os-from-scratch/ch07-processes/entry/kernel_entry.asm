; ch07-processes/entry/kernel_entry.asm
[bits 32]
[extern kernel_main]
call kernel_main
jmp $
