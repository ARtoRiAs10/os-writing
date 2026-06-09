/* final-os/drivers/timer.h */
#ifndef TIMER_H
#define TIMER_H
void         init_timer(unsigned int frequency);
void         timer_tick(void);
unsigned int get_tick  (void);
void         sleep_ms  (unsigned int ms);
#endif
