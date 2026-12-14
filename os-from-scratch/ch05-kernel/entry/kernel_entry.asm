[bits 32]
[extern main]
[global _start]

_start:
    call main
    jmp $  ; kernel main() must not return
