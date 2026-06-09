/* ch05-kernel/util.h — utility types and functions */
#ifndef UTIL_H
#define UTIL_H

typedef unsigned char  uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int   uint32_t;

void mem_copy  (char *src, char *dest, int n);
void mem_set   (char *dest, char val,  int n);
int  str_len   (const char *s);
void int_to_str(int value, char *buf);
void uint_to_hex(unsigned int value, char *buf);

#endif
