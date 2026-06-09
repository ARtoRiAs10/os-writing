/* ============================================================
 * ch06-drivers/low_level.c
 * Low-level port I/O functions for talking to hardware devices.
 *
 * CONCEPTS:
 *   - I/O address space: separate from memory, accessed via IN/OUT instructions
 *   - Port = address in I/O space mapped to device controller register
 *   - Inline assembly in C: lets us use IN/OUT which C can't express natively
 *
 * GCC inline assembly syntax:
 *   __asm__("instruction" : output_operands : input_operands : clobbers);
 *   %%reg  = register (double % because % is an escape char in format strings)
 *   "=a"   = output: write result into a variable (using EAX)
 *   "d"    = input:  read value from variable into EDX
 * ============================================================ */

#include "low_level.h"

/* Read a byte (8 bits) from the specified I/O port.
 * IN instruction: AL = [port]                              */
unsigned char port_byte_in(unsigned short port) {
    unsigned char result;
    __asm__("in %%dx, %%al"
            : "=a" (result)     /* output: AL → result */
            : "d"  (port));     /* input:  port → DX   */
    return result;
}

/* Write a byte to the specified I/O port.
 * OUT instruction: [port] = AL                            */
void port_byte_out(unsigned short port, unsigned char data) {
    __asm__("out %%al, %%dx"
            :                           /* no output */
            : "a" (data), "d" (port)); /* AL=data, DX=port */
}

/* Read a word (16 bits) from the specified I/O port.     */
unsigned short port_word_in(unsigned short port) {
    unsigned short result;
    __asm__("in %%dx, %%ax"
            : "=a" (result)
            : "d"  (port));
    return result;
}

/* Write a word to the specified I/O port.                */
void port_word_out(unsigned short port, unsigned short data) {
    __asm__("out %%ax, %%dx"
            :
            : "a" (data), "d" (port));
}

/* Small I/O delay — some older hardware needs time between port accesses.
 * Writing to port 0x80 (POST card port) is a harmless 1–4 µs delay.  */
void io_wait(void) {
    __asm__("outb %%al, $0x80" : : "a" (0));
}

/* Copy n bytes from src to dest.                         */
void memory_copy(char *source, char *dest, int n_bytes) {
    int i;
    for (i = 0; i < n_bytes; i++) {
        *(dest + i) = *(source + i);
    }
}

/* Set n bytes starting at dest to value.                 */
void memory_set(char *dest, char val, int n_bytes) {
    int i;
    for (i = 0; i < n_bytes; i++) {
        *(dest + i) = val;
    }
}

/* Return length of null-terminated string.               */
int string_length(char *str) {
    int i = 0;
    while (str[i] != '\0') i++;
    return i;
}

/* Convert integer to string (decimal).                   */
void int_to_string(int value, char *buf) {
    if (value == 0) {
        buf[0] = '0';
        buf[1] = '\0';
        return;
    }
    int i = 0;
    int negative = 0;
    if (value < 0) {
        negative = 1;
        value = -value;
    }
    char tmp[12];
    while (value > 0) {
        tmp[i++] = '0' + (value % 10);
        value /= 10;
    }
    int j = 0;
    if (negative) buf[j++] = '-';
    int k;
    for (k = i - 1; k >= 0; k--) {
        buf[j++] = tmp[k];
    }
    buf[j] = '\0';
}

/* Convert integer to hex string "0xXXXXXXXX".           */
void int_to_hex(unsigned int value, char *buf) {
    buf[0] = '0';
    buf[1] = 'x';
    int i;
    for (i = 0; i < 8; i++) {
        int nibble = (value >> (28 - i * 4)) & 0xF;
        buf[2 + i] = nibble < 10 ? '0' + nibble : 'A' + nibble - 10;
    }
    buf[10] = '\0';
}
