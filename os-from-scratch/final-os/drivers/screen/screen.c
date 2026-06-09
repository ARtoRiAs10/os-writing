/* ============================================================
 * ch06-drivers/screen/screen.c
 * VGA Text Mode Screen Driver
 *
 * HARDWARE OVERVIEW:
 *   - VGA text mode: 80 columns × 25 rows = 2000 character cells
 *   - Each cell: 2 bytes → [ASCII code] [attribute byte]
 *   - Attribute byte: high nibble = bg colour, low nibble = fg colour
 *   - Buffer starts at physical address 0xB8000
 *   - Hardware cursor position controlled via I/O ports 0x3D4/0x3D5
 *
 * CURSOR REGISTERS:
 *   Port 0x3D4 = Control register (select which internal register to access)
 *   Port 0x3D5 = Data register (read/write the selected register)
 *   Register 14 (0x0E) = cursor high byte (character offset, not byte offset)
 *   Register 15 (0x0F) = cursor low byte
 *
 * PUBLIC API:
 *   print(msg)                 — print at current cursor
 *   print_at(msg, col, row)   — print at specific position
 *   clear_screen()             — clear display
 *   kprint_int(n)              — print integer
 *   kprint_hex(n)              — print hex value
 * ============================================================ */

#include "screen.h"
#include "../low_level.h"

/* ---- Private helpers (static = file-scope only) ---- */

static int get_screen_offset(int col, int row) {
    return 2 * (row * MAX_COLS + col);
}

static int get_cursor(void) {
    /* Read the cursor's character position (not byte offset).
     * We read two bytes (high and low) and combine them.         */
    port_byte_out(REG_SCREEN_CTRL, 14);               /* Select reg 14 */
    int offset = port_byte_in(REG_SCREEN_DATA) << 8;  /* High byte     */
    port_byte_out(REG_SCREEN_CTRL, 15);               /* Select reg 15 */
    offset += port_byte_in(REG_SCREEN_DATA);           /* Low byte      */
    return offset * 2;  /* Convert char offset → byte offset */
}

static void set_cursor(int offset) {
    offset /= 2;   /* Convert byte offset → char offset */
    port_byte_out(REG_SCREEN_CTRL, 14);
    port_byte_out(REG_SCREEN_DATA, (unsigned char)(offset >> 8));
    port_byte_out(REG_SCREEN_CTRL, 15);
    port_byte_out(REG_SCREEN_DATA, (unsigned char)(offset & 0xFF));
}

/* Scroll screen up by one row when cursor goes past the last row.  */
static int handle_scrolling(int cursor_offset) {
    /* If cursor is within the screen, do nothing.                  */
    if (cursor_offset < MAX_ROWS * MAX_COLS * 2) {
        return cursor_offset;
    }

    /* Shift every row up by one: copy row[i] → row[i-1]          */
    int i;
    for (i = 1; i < MAX_ROWS; i++) {
        memory_copy(
            (char*)(VIDEO_ADDRESS + get_screen_offset(0, i)),
            (char*)(VIDEO_ADDRESS + get_screen_offset(0, i - 1)),
            MAX_COLS * 2
        );
    }

    /* Clear the last row (fill with spaces + default attribute)   */
    char *last_line = (char*)(VIDEO_ADDRESS + get_screen_offset(0, MAX_ROWS - 1));
    for (i = 0; i < MAX_COLS * 2; i += 2) {
        last_line[i]   = ' ';
        last_line[i+1] = WHITE_ON_BLACK;
    }

    /* Return cursor positioned at the start of the last visible row */
    cursor_offset -= 2 * MAX_COLS;
    return cursor_offset;
}

/* ---- Core character output ---- */
static void print_char(char character, int col, int row, char attribute_byte) {
    unsigned char *vidmem = (unsigned char*) VIDEO_ADDRESS;

    if (!attribute_byte) {
        attribute_byte = WHITE_ON_BLACK;
    }

    int offset;
    if (col >= 0 && row >= 0) {
        offset = get_screen_offset(col, row);
    } else {
        offset = get_cursor();  /* Use current cursor position */
    }

    if (character == '\n') {
        /* Newline: advance to the start of the next row */
        int rows = offset / (2 * MAX_COLS);
        offset = get_screen_offset(MAX_COLS - 1, rows);
    } else if (character == '\r') {
        /* Carriage return: go to start of current row */
        int rows = offset / (2 * MAX_COLS);
        offset = get_screen_offset(0, rows);
        set_cursor(offset);
        return;
    } else if (character == '\t') {
        /* Tab: advance to next 8-char boundary */
        int char_offset = offset / 2;
        int tab_stop = ((char_offset / 8) + 1) * 8;
        offset = tab_stop * 2;
    } else if (character == '\b') {
        /* Backspace: move cursor back one */
        if (offset >= 2) {
            offset -= 2;
            vidmem[offset]   = ' ';
            vidmem[offset+1] = attribute_byte;
        }
        set_cursor(offset);
        return;
    } else {
        vidmem[offset]   = character;
        vidmem[offset+1] = attribute_byte;
    }

    /* Advance cursor by one cell */
    offset += 2;

    /* Handle scrolling if we went past the last row */
    offset = handle_scrolling(offset);

    set_cursor(offset);
}

/* ---- Public API ---- */

void clear_screen(void) {
    int row, col;
    for (row = 0; row < MAX_ROWS; row++) {
        for (col = 0; col < MAX_COLS; col++) {
            print_char(' ', col, row, WHITE_ON_BLACK);
        }
    }
    set_cursor(get_screen_offset(0, 0));
}

/* Print string at specific (col, row). Use -1,-1 for current cursor. */
void print_at(char *message, int col, int row) {
    if (col >= 0 && row >= 0) {
        set_cursor(get_screen_offset(col, row));
    }
    int i = 0;
    while (message[i] != '\0') {
        print_char(message[i], -1, -1, WHITE_ON_BLACK);
        i++;
    }
}

/* Print string at current cursor position. */
void print(char *message) {
    print_at(message, -1, -1);
}

/* Print string with colour attribute. */
void print_colour(char *message, char attribute) {
    int i = 0;
    while (message[i]) {
        print_char(message[i], -1, -1, attribute);
        i++;
    }
}

/* Print an integer (decimal). */
void kprint_int(int value) {
    char buf[16];
    int_to_string(value, buf);
    print(buf);
}

/* Print an unsigned int in hex format "0xXXXXXXXX". */
void kprint_hex(unsigned int value) {
    char buf[12];
    int_to_hex(value, buf);
    print(buf);
}

/* Print a backtrace separator line. */
void print_separator(void) {
    print("----------------------------------------\n");
}
