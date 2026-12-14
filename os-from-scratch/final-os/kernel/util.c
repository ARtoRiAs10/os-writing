/* final-os/kernel/util.c */
#include "util.h"

void mem_copy(char *src, char *dest, int n) {
    int i; for (i = 0; i < n; i++) dest[i] = src[i];
}
void mem_set(char *dest, char val, int n) {
    int i; for (i = 0; i < n; i++) dest[i] = val;
}
int mem_cmp(char *a, char *b, int n) {
    int i; for (i = 0; i < n; i++) { if (a[i]!=b[i]) return a[i]-b[i]; } return 0;
}
int str_len(const char *s) {
    int i = 0; while (s[i]) i++; return i;
}
int str_cmp(const char *a, const char *b) {
    int i = 0;
    while (a[i] && b[i] && a[i]==b[i]) i++;
    return (unsigned char)a[i] - (unsigned char)b[i];
}
void str_cpy(char *dest, const char *src) {
    int i = 0; while ((dest[i] = src[i])) i++;
}
void str_cat(char *dest, const char *src) {
    int d = str_len(dest), s = 0;
    while ((dest[d++] = src[s++]));
}
int str_ncmp(const char *a, const char *b, int n) {
    int i;
    for (i = 0; i < n; i++) {
        if (a[i] != b[i]) return (unsigned char)a[i]-(unsigned char)b[i];
        if (!a[i]) return 0;
    }
    return 0;
}
void int_to_str(int value, char *buf) {
    if (value == 0) { buf[0]='0'; buf[1]='\0'; return; }
    int i=0, neg=0;
    unsigned int mag;
    if (value<0) { neg=1; mag=(unsigned int)(-(value+1))+1u; } else { mag=(unsigned int)value; }
    char tmp[12];
    while (mag>0) { tmp[i++]='0'+(mag%10); mag/=10; }
    int j=0;
    if (neg) buf[j++]='-';
    int k; for (k=i-1;k>=0;k--) buf[j++]=tmp[k];
    buf[j]='\0';
}
void uint_to_hex(uint32_t value, char *buf) {
    buf[0]='0'; buf[1]='x';
    int i;
    for (i=0;i<8;i++) {
        int n=(value>>(28-i*4))&0xF;
        buf[2+i]=n<10?'0'+n:'A'+n-10;
    }
    buf[10]='\0';
}
int str_to_int(const char *s) {
    int r=0, neg=0, i=0;
    if (s[0]=='-'){neg=1;i++;}
    while (s[i]>='0'&&s[i]<='9') r=r*10+(s[i++]-'0');
    return neg?-r:r;
}
