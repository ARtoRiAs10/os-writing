/* ch06-drivers/keyboard/keyboard.h */
#ifndef KEYBOARD_H
#define KEYBOARD_H

#define IRQ1 1   /* Keyboard IRQ number (IRQ1 → INT 33 after remap) */

void init_keyboard (void);
char kb_read       (void);
char kb_peek       (void);
void kb_readline   (char *buf, int max_len);

#endif
