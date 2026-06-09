/* final-os/drivers/timer.c — PIT Timer Driver */
#include "timer.h"
#include "low_level.h"
#include "screen/screen.h"

static unsigned int tick_count = 0;

/* Called by whoever owns IRQ0 (scheduler or this driver) */
void timer_tick(void) { tick_count++; }

/* Init PIT frequency without registering IRQ handler
   (the scheduler registers IRQ0 for its own tick) */
void init_timer(unsigned int frequency) {
    unsigned int divisor = 1193180 / frequency;
    port_byte_out(0x43, 0x36);
    port_byte_out(0x40, (unsigned char)(divisor & 0xFF));
    port_byte_out(0x40, (unsigned char)((divisor >> 8) & 0xFF));
    print("Timer initialised at ");
    kprint_int((int)frequency);
    print(" Hz.\n");
}

unsigned int get_tick(void) { return tick_count; }

void sleep_ms(unsigned int ms) {
    unsigned int start = tick_count;
    while (tick_count < start + ms);
}
