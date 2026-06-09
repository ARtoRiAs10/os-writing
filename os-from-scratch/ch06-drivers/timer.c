/* ============================================================
 * ch06-drivers/timer.c
 * Programmable Interval Timer (PIT 8253/8254) Driver
 *
 * The PIT generates IRQ0 at a configurable frequency.
 * We use it to maintain a system tick counter (uptime).
 *
 * PIT I/O PORTS:
 *   0x40 = Channel 0 data (read/write)
 *   0x41 = Channel 1 data
 *   0x42 = Channel 2 data
 *   0x43 = Mode/Command register
 *
 * BASE FREQUENCY: 1,193,180 Hz (1.193 MHz)
 * To get frequency F: divisor = 1193180 / F
 * divisor = 1193180 / 100 = 11931 for 100 Hz (10ms ticks)
 * ============================================================ */

#include "timer.h"
#include "low_level.h"
#include "interrupts.h"
#include "screen/screen.h"

static unsigned int tick_count = 0;

static void timer_callback(registers_t *regs) {
    (void)regs;
    tick_count++;
}

void init_timer(unsigned int frequency) {
    register_interrupt_handler(IRQ0, timer_callback);

    /* Calculate PIT divisor for the requested frequency */
    unsigned int divisor = 1193180 / frequency;

    /* Send mode command byte:
     * 0x36 = 0b00110110
     *   bits 7-6: 00 = Channel 0
     *   bits 5-4: 11 = Access mode: lo/hi byte
     *   bits 3-1: 011 = Mode 3 (square wave)
     *   bit    0: 0 = 16-bit binary
     */
    port_byte_out(0x43, 0x36);

    /* Send divisor (lo byte first, then hi byte) */
    port_byte_out(0x40, (unsigned char)(divisor & 0xFF));
    port_byte_out(0x40, (unsigned char)((divisor >> 8) & 0xFF));

    print("Timer initialised at ");
    kprint_int(frequency);
    print(" Hz.\n");
}

unsigned int get_tick(void) {
    return tick_count;
}

/* Busy-wait for approximately ms milliseconds.
 * Accuracy depends on timer frequency.         */
void sleep_ms(unsigned int ms) {
    unsigned int start = tick_count;
    /* Assumes timer at 1000 Hz for exact ms; adjust if different */
    while (tick_count < start + ms) {
        /* Spin */
    }
}
