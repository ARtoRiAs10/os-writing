/* ch06-drivers/low_level.h */
#ifndef LOW_LEVEL_H
#define LOW_LEVEL_H

unsigned char  port_byte_in (unsigned short port);
void           port_byte_out(unsigned short port, unsigned char  data);
unsigned short port_word_in (unsigned short port);
void           port_word_out(unsigned short port, unsigned short data);
void           io_wait      (void);
void           memory_copy  (char *source, char *dest, int n_bytes);
void           memory_set   (char *dest, char val, int n_bytes);
int            string_length(char *str);
void           int_to_string(int value, char *buf);
void           int_to_hex   (unsigned int value, char *buf);

#endif
