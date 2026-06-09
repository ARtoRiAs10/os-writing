/* ============================================================
 * ch06-drivers/keyboard/keyboard.c
 * PS/2 Keyboard Driver
 *
 * HOW IT WORKS:
 *   - Every keypress fires IRQ1 (mapped to INT 33 after PIC remap)
 *   - The keyboard controller puts a "scan code" in port 0x60
 *   - We read it, convert it to ASCII, and store in a ring buffer
 *   - Scan codes: press = 0x01-0x58, release = 0x81-0xD8 (set bit 7)
 *
 * I/O PORTS:
 *   0x60 = Data port (read: scan code; write: command to keyboard)
 *   0x64 = Status/command port
 *
 * RING BUFFER:
 *   Characters are stored in a circular buffer.
 *   kb_read()  — blocks until a character is available.
 *   kb_peek()  — returns 0 if buffer empty, else the next char.
 * ============================================================ */

#include "keyboard.h"
#include "../low_level.h"
#include "../interrupts.h"
#include "../screen/screen.h"

#define KB_DATA_PORT    0x60
#define KB_STATUS_PORT  0x64
#define KB_BUFFER_SIZE  256

/* ---- US QWERTY Scan Code → ASCII mapping ---- */
/* Index = scan code, value = ASCII (0 = non-printable) */
static const char sc_ascii[] = {
    0,    0,   '1', '2', '3', '4', '5', '6',  /* 0x00-0x07 */
    '7', '8', '9', '0', '-', '=',  '\b', '\t', /* 0x08-0x0F */
    'q', 'w', 'e', 'r', 't', 'y', 'u', 'i',   /* 0x10-0x17 */
    'o', 'p', '[', ']', '\n',  0,  'a', 's',   /* 0x18-0x1F */
    'd', 'f', 'g', 'h', 'j', 'k', 'l', ';',   /* 0x20-0x27 */
    '\'','`',  0,  '\\','z', 'x', 'c', 'v',   /* 0x28-0x2F */
    'b', 'n', 'm', ',', '.', '/',  0,  '*',    /* 0x30-0x37 */
    0,  ' ',   0,   0,   0,   0,   0,   0,     /* 0x38-0x3F (space at 0x39) */
    0,   0,   0,   0,   0,   0,   0,   '7',   /* 0x40-0x47 */
    '8', '9', '-', '4', '5', '6', '+', '1',   /* 0x48-0x4F */
    '2', '3', '0', '.',  0,   0,   0,   0,    /* 0x50-0x57 */
};

/* Shifted versions of printable chars */
static const char sc_ascii_shift[] = {
    0,    0,   '!', '@', '#', '$', '%', '^',
    '&', '*', '(', ')', '_', '+', '\b', '\t',
    'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I',
    'O', 'P', '{', '}', '\n',  0,  'A', 'S',
    'D', 'F', 'G', 'H', 'J', 'K', 'L', ':',
    '"', '~',  0,  '|', 'Z', 'X', 'C', 'V',
    'B', 'N', 'M', '<', '>', '?',  0,  '*',
    0,  ' ',
};

/* ---- Ring buffer ---- */
static char    kb_buffer[KB_BUFFER_SIZE];
static int     kb_buf_head = 0;   /* Write index */
static int     kb_buf_tail = 0;   /* Read index  */
static int     shift_held  = 0;
static int     caps_lock   = 0;

static void kb_buf_write(char c) {
    int next = (kb_buf_head + 1) % KB_BUFFER_SIZE;
    if (next != kb_buf_tail) {   /* Not full */
        kb_buffer[kb_buf_head] = c;
        kb_buf_head = next;
    }
    /* If full, drop the character (overflow handling) */
}

/* ---- IRQ1 Handler ---- */
static void keyboard_callback(registers_t *regs) {
    (void)regs;

    unsigned char scan_code = port_byte_in(KB_DATA_PORT);

    /* Handle key release (bit 7 set) */
    if (scan_code & 0x80) {
        unsigned char released = scan_code & 0x7F;
        if (released == 0x2A || released == 0x36) shift_held = 0;
        return;
    }

    /* Handle special keys */
    switch (scan_code) {
        case 0x2A: case 0x36:          /* Left/Right Shift pressed */
            shift_held = 1;
            return;
        case 0x3A:                     /* Caps Lock */
            caps_lock = !caps_lock;
            return;
        case 0x01:                     /* Escape */
            kb_buf_write(0x1B);
            return;
        default:
            break;
    }

    /* Convert scan code to ASCII */
    if (scan_code < sizeof(sc_ascii)) {
        char c;
        if (shift_held) {
            c = (scan_code < sizeof(sc_ascii_shift)) ? sc_ascii_shift[scan_code] : 0;
        } else {
            c = sc_ascii[scan_code];
        }

        /* Apply caps lock to letters */
        if (caps_lock && c >= 'a' && c <= 'z') c -= 32;
        if (caps_lock && c >= 'A' && c <= 'Z') c += 32;

        if (c) {
            kb_buf_write(c);
        }
    }
}

/* ---- Public API ---- */

void init_keyboard(void) {
    register_interrupt_handler(IRQ1, keyboard_callback);
    print("Keyboard driver initialised.\n");
}

/* Read one character (blocks until available) */
char kb_read(void) {
    while (kb_buf_head == kb_buf_tail) {
        /* Spin-wait — in a real OS, we'd yield here */
    }
    char c = kb_buffer[kb_buf_tail];
    kb_buf_tail = (kb_buf_tail + 1) % KB_BUFFER_SIZE;
    return c;
}

/* Check if a character is available without blocking */
char kb_peek(void) {
    if (kb_buf_head == kb_buf_tail) return 0;
    return kb_buffer[kb_buf_tail];
}

/* Read a full line (until Enter) into buf, max len chars.
 * Echo characters to screen as they're typed.           */
void kb_readline(char *buf, int max_len) {
    int i = 0;
    char c;

    while (i < max_len - 1) {
        c = kb_read();

        if (c == '\n' || c == '\r') {
            print("\n");
            break;
        }

        if (c == '\b') {    /* Backspace */
            if (i > 0) {
                i--;
                print("\b");
            }
            continue;
        }

        buf[i++] = c;

        /* Echo character */
        char echo[2] = {c, '\0'};
        print(echo);
    }

    buf[i] = '\0';
}
