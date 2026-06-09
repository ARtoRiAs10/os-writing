/* ch05-kernel/util.c */
#include "util.h"

void mem_copy(char *src, char *dest, int n) {
    int i; for (i = 0; i < n; i++) dest[i] = src[i];
}
void mem_set(char *dest, char val, int n) {
    int i; for (i = 0; i < n; i++) dest[i] = val;
}
int str_len(const char *s) {
    int i = 0; while (s[i]) i++; return i;
}
void int_to_str(int value, char *buf) {
    if (value == 0) { buf[0]='0'; buf[1]='\0'; return; }
    int i=0; char tmp[12];
    if (value < 0) { buf[i++]='-'; value=-value; }
    int j=0;
    while (value>0) { tmp[j++]='0'+(value%10); value/=10; }
    int k; for (k=j-1;k>=0;k--) buf[i++]=tmp[k];
    buf[i]='\0';
}
void uint_to_hex(unsigned int value, char *buf) {
    buf[0]='0'; buf[1]='x';
    int i;
    for (i=0;i<8;i++){
        int n=(value>>(28-i*4))&0xF;
        buf[2+i]=n<10?'0'+n:'A'+n-10;
    }
    buf[10]='\0';
}
