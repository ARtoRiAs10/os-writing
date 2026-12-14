/* Host mocks for ATA disk + screen used by fs.c unit tests.
   The "disk" is a RAM array; screen output is swallowed. */
#include <string.h>

static unsigned char disk[256 * 512];

void init_ata(void) {}
int ata_identify(void) { return 0; }

int ata_read(unsigned int lba, unsigned char count, unsigned short *buf) {
    if (lba + count > 256) return -1;
    memcpy(buf, disk + (size_t)lba * 512, (size_t)count * 512);
    return 0;
}

int ata_write(unsigned int lba, unsigned char count, unsigned short *buf) {
    if (lba + count > 256) return -1;
    memcpy(disk + (size_t)lba * 512, buf, (size_t)count * 512);
    return 0;
}

void print(const char *s) { (void)s; }
void kprint_int(int value) { (void)value; }
void kprint_hex(unsigned int value) { (void)value; }

/* low_level memory/string helpers (host implementations) */
void memory_set(unsigned char *dest, unsigned char val, unsigned int n) {
    for (unsigned int i = 0; i < n; i++) dest[i] = val;
}
void memory_copy(unsigned char *src, unsigned char *dest, unsigned int n) {
    for (unsigned int i = 0; i < n; i++) dest[i] = src[i];
}
int string_length(const char *s) {
    int i = 0;
    while (s[i]) i++;
    return i;
}
