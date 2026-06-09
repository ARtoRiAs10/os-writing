/* final-os/drivers/interrupts.c — IDT, PIC, ISR/IRQ dispatcher */
#include "interrupts.h"
#include "low_level.h"
#include "screen/screen.h"

/* ---- IDT Gate Descriptor (8 bytes) ---- */
typedef struct {
    unsigned short offset_low;
    unsigned short selector;
    unsigned char  zero;
    unsigned char  type_attr;
    unsigned short offset_high;
} __attribute__((packed)) idt_gate_t;

typedef struct {
    unsigned short limit;
    unsigned int   base;
} __attribute__((packed)) idt_reg_t;

#define IDT_ENTRIES 256
static idt_gate_t idt[IDT_ENTRIES];
static idt_reg_t  idt_reg;

static void set_idt_gate(int n, unsigned int handler) {
    idt[n].offset_low  = handler & 0xFFFF;
    idt[n].selector    = 0x08;
    idt[n].zero        = 0;
    idt[n].type_attr   = 0x8E;
    idt[n].offset_high = (handler >> 16) & 0xFFFF;
}

static void load_idt(void) {
    idt_reg.base  = (unsigned int)&idt;
    idt_reg.limit = IDT_ENTRIES * sizeof(idt_gate_t) - 1;
    __asm__("lidt (%0)" : : "r"(&idt_reg));
}

/* ---- IRQ handler table ---- */
isr_t irq_handlers[16];

void register_interrupt_handler(unsigned char n, isr_t handler) {
    irq_handlers[n] = handler;
}

/* ---- Exception messages ---- */
static const char *exc_msg[] = {
    "Division By Zero","Debug","NMI","Breakpoint","Overflow",
    "Bound Range","Invalid Opcode","No FPU","Double Fault","",
    "Bad TSS","Segment Not Present","Stack Fault","General Protection",
    "Page Fault","Reserved","FPU Error","Alignment","Machine Check",
    "SIMD Float"
};

/* ---- C-level ISR handler (called by ASM stub) ---- */
void isr_handler(registers_t *regs) {
    print_colour("\n[EXCEPTION] ", WHITE_ON_RED);
    if (regs->int_no < 20)
        print_colour((char*)exc_msg[regs->int_no], WHITE_ON_RED);
    print_colour(" (INT=", WHITE_ON_RED);
    kprint_int((int)regs->int_no);
    print_colour(" ERR=", WHITE_ON_RED);
    kprint_int((int)regs->err_code);
    print_colour(")\nHalted.\n", WHITE_ON_RED);
    for (;;);
}

/* ---- C-level IRQ handler (called by ASM stub) ---- */
void irq_handler(registers_t *regs) {
    if (regs->int_no >= 40) port_byte_out(0xA0, 0x20);
    port_byte_out(0x20, 0x20);
    if (irq_handlers[regs->int_no - 32])
        irq_handlers[regs->int_no - 32](regs);
}

/* ---- PIC remapping ---- */
static void remap_pic(void) {
    unsigned char m1 = port_byte_in(0x21);
    unsigned char m2 = port_byte_in(0xA1);
    port_byte_out(0x20, 0x11); port_byte_out(0xA0, 0x11);
    port_byte_out(0x21, 0x20); port_byte_out(0xA1, 0x28);
    port_byte_out(0x21, 0x04); port_byte_out(0xA1, 0x02);
    port_byte_out(0x21, 0x01); port_byte_out(0xA1, 0x01);
    port_byte_out(0x21, m1);   port_byte_out(0xA1, m2);
}

/* ---- IDT initialisation ---- */
void init_idt(void) {
    remap_pic();

    /* CPU Exceptions 0-19 */
    set_idt_gate(0,  (unsigned int)isr0);
    set_idt_gate(1,  (unsigned int)isr1);
    set_idt_gate(2,  (unsigned int)isr2);
    set_idt_gate(3,  (unsigned int)isr3);
    set_idt_gate(4,  (unsigned int)isr4);
    set_idt_gate(5,  (unsigned int)isr5);
    set_idt_gate(6,  (unsigned int)isr6);
    set_idt_gate(7,  (unsigned int)isr7);
    set_idt_gate(8,  (unsigned int)isr8);
    set_idt_gate(13, (unsigned int)isr13);
    set_idt_gate(14, (unsigned int)isr14);

    /* Hardware IRQs 32-47 */
    set_idt_gate(32, (unsigned int)irq0);
    set_idt_gate(33, (unsigned int)irq1);
    set_idt_gate(34, (unsigned int)irq2);
    set_idt_gate(35, (unsigned int)irq3);
    set_idt_gate(36, (unsigned int)irq4);
    set_idt_gate(37, (unsigned int)irq5);
    set_idt_gate(38, (unsigned int)irq6);
    set_idt_gate(39, (unsigned int)irq7);
    set_idt_gate(40, (unsigned int)irq8);
    set_idt_gate(41, (unsigned int)irq9);
    set_idt_gate(42, (unsigned int)irq10);
    set_idt_gate(43, (unsigned int)irq11);
    set_idt_gate(44, (unsigned int)irq12);
    set_idt_gate(45, (unsigned int)irq13);
    set_idt_gate(46, (unsigned int)irq14);
    set_idt_gate(47, (unsigned int)irq15);

    load_idt();
    __asm__("sti");
    print("IDT initialised. Interrupts enabled.\n");
}
