/* ch06-drivers/timer.h */
#ifndef TIMER_H
#define TIMER_H

#define IRQ0 0   /* Timer IRQ number */

void         init_timer(unsigned int frequency);
unsigned int get_tick  (void);
void         sleep_ms  (unsigned int ms);

#endif
