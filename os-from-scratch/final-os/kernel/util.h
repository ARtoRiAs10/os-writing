/* final-os/kernel/util.h — shared utility types and macros */
#ifndef UTIL_H
#define UTIL_H

typedef unsigned char  uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int   uint32_t;
typedef int            int32_t;

#ifndef NULL
#define NULL  0
#endif
#ifndef TRUE
#define TRUE  1
#endif
#ifndef FALSE
#define FALSE 0
#endif

/* Memory operations */
void  mem_copy(char *src, char *dest, int n);
void  mem_set (char *dest, char val, int n);
int   mem_cmp (char *a, char *b, int n);

/* String operations */
int   str_len (const char *s);
int   str_cmp (const char *a, const char *b);
void  str_cpy (char *dest, const char *src);
void  str_cat (char *dest, const char *src);
int   str_ncmp(const char *a, const char *b, int n);

/* Number conversions */
void  int_to_str(int value, char *buf);
void  uint_to_hex(uint32_t value, char *buf);
int   str_to_int(const char *s);

#endif
