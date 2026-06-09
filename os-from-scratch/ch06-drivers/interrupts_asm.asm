; ============================================================
; ch06-drivers/interrupts_asm.asm
; Assembly stubs for ISR (CPU exceptions) and IRQ (hardware) handlers.
;
; WHY ASSEMBLY?
;   When an interrupt fires, the CPU pushes certain registers
;   automatically. We need to save the rest and call our C handler.
;   The C compiler can't generate this "interrupt entry" code for us.
;
; FLOW FOR EACH INTERRUPT:
;   1. CPU saves: SS, ESP, EFLAGS, CS, EIP (and error code for some)
;   2. Our stub saves: EAX, ECX, EDX, EBX, ESP, EBP, ESI, EDI, DS
;   3. Call C handler: isr_handler() or irq_handler()
;   4. Restore registers
;   5. iret (return from interrupt — restores CPU-saved state)
;
; BUILD: nasm interrupts_asm.asm -f elf -o interrupts_asm.o
; ============================================================

[bits 32]

[extern isr_handler]   ; C function for CPU exceptions
[extern irq_handler]   ; C function for hardware IRQs

; ---- Macro: ISR stub (no error code pushed by CPU) ----
%macro ISR_NOERRCODE 1
[global isr%1]
isr%1:
    cli
    push byte 0         ; Push dummy error code (CPU didn't push one)
    push byte %1        ; Push interrupt number
    jmp isr_common_stub
%endmacro

; ---- Macro: ISR stub (CPU pushes error code automatically) ----
%macro ISR_ERRCODE 1
[global isr%1]
isr%1:
    cli
    push byte %1        ; Push interrupt number (error code already on stack)
    jmp isr_common_stub
%endmacro

; ---- Macro: IRQ stub ----
%macro IRQ 2
[global irq%1]
irq%1:
    cli
    push byte 0         ; Dummy error code
    push byte %2        ; Interrupt number (IRQn + 32)
    jmp irq_common_stub
%endmacro

; ---- CPU Exception Stubs ----
ISR_NOERRCODE  0    ; Divide by Zero
ISR_NOERRCODE  1    ; Debug
ISR_NOERRCODE  2    ; Non-Maskable Interrupt
ISR_NOERRCODE  3    ; Breakpoint
ISR_NOERRCODE  4    ; Overflow
ISR_NOERRCODE  5    ; Bound Range Exceeded
ISR_NOERRCODE  6    ; Invalid Opcode
ISR_NOERRCODE  7    ; Device Not Available
ISR_ERRCODE    8    ; Double Fault        (CPU pushes error code)
ISR_NOERRCODE  9    ; Coprocessor Segment Overrun
ISR_ERRCODE   10    ; Invalid TSS
ISR_ERRCODE   11    ; Segment Not Present
ISR_ERRCODE   12    ; Stack-Segment Fault
ISR_ERRCODE   13    ; General Protection Fault
ISR_ERRCODE   14    ; Page Fault
ISR_NOERRCODE 15    ; Reserved
ISR_NOERRCODE 16    ; x87 Floating Point Exception
ISR_ERRCODE   17    ; Alignment Check
ISR_NOERRCODE 18    ; Machine Check
ISR_NOERRCODE 19    ; SIMD Floating Point Exception

; ---- Hardware IRQ Stubs (remapped to INT 32-47) ----
IRQ  0, 32    ; IRQ0  → INT 32  (Programmable Interval Timer)
IRQ  1, 33    ; IRQ1  → INT 33  (Keyboard)
IRQ  2, 34    ; IRQ2  → INT 34  (Cascade for slave PIC)
IRQ  3, 35    ; IRQ3  → INT 35  (COM2)
IRQ  4, 36    ; IRQ4  → INT 36  (COM1)
IRQ  5, 37    ; IRQ5  → INT 37  (LPT2)
IRQ  6, 38    ; IRQ6  → INT 38  (Floppy)
IRQ  7, 39    ; IRQ7  → INT 39  (LPT1 / spurious)
IRQ  8, 40    ; IRQ8  → INT 40  (CMOS Real-Time Clock)
IRQ  9, 41    ; IRQ9  → INT 41
IRQ 10, 42    ; IRQ10 → INT 42
IRQ 11, 43    ; IRQ11 → INT 43
IRQ 12, 44    ; IRQ12 → INT 44  (PS/2 Mouse)
IRQ 13, 45    ; IRQ13 → INT 45  (FPU)
IRQ 14, 46    ; IRQ14 → INT 46  (ATA Primary)
IRQ 15, 47    ; IRQ15 → INT 47  (ATA Secondary)

; ---- Common ISR handler stub ----
isr_common_stub:
    pusha                ; Push EAX, ECX, EDX, EBX, ESP, EBP, ESI, EDI

    ; Save DS and set kernel data segment
    mov ax, ds
    push eax
    mov ax, 0x10        ; Kernel data segment selector
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    push esp            ; Pass pointer to saved registers as argument
    call isr_handler
    add  esp, 4         ; Clean up argument

    ; Restore DS
    pop eax
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    popa                ; Restore general registers
    add esp, 8          ; Clean up error code + interrupt number
    iret                ; Return from interrupt (restores EIP, CS, EFLAGS, ESP, SS)

; ---- Common IRQ handler stub ----
irq_common_stub:
    pusha
    mov ax, ds
    push eax
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    push esp
    call irq_handler
    add  esp, 4

    pop eax
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    popa
    add esp, 8
    iret
