/* ============================================================
 * ch05-kernel/kernel.c
 * Minimal C kernel — our first kernel entry point.
 *
 * This is the simplest possible kernel:
 *   - Runs in 32-bit protected mode (loaded by boot sector)
 *   - No standard library (freestanding compilation)
 *   - Writes directly to VGA text buffer at 0xB8000
 *
 * BUILD:
 *   gcc -ffreestanding -m32 -c kernel.c -o kernel.o
 *   ld  -m elf_i386 -o kernel.bin -Ttext 0x1000 \
 *       kernel_entry.o kernel.o --oformat binary
 * ============================================================ */

/* VGA text buffer: 80 columns × 25 rows, 2 bytes per cell.
 * Byte 0: ASCII character
 * Byte 1: Attribute (0x0F = white on black)                   */
#define VIDEO_MEMORY  ((char*) 0xB8000)
#define VGA_WIDTH     80
#define VGA_HEIGHT    25
#define WHITE_ON_BLACK 0x0F

/* ---- Forward declarations ---- */
void print_at(const char *msg, int col, int row);
void print(const char *msg);
void clear_screen(void);
int  strlen(const char *s);

/* ---- Kernel Entry Point ---- */
void main(void) {
    clear_screen();

    print_at("=== My Simple OS Kernel ===", 26, 0);
    print_at("Running in 32-bit Protected Mode", 24, 1);
    print_at("Loaded and executing C code!", 26, 3);
    print_at("Video memory: 0xB8000", 29, 4);
    print_at("No BIOS needed.", 32, 6);

    /* Demonstrate pointer access to video memory */
    char *vid = VIDEO_MEMORY;
    int offset = 2 * (12 * VGA_WIDTH + 36);  /* Row 12, col 36 */
    vid[offset]   = '*';
    vid[offset+1] = 0x4F;  /* White on red — a coloured marker */
    vid[offset+2] = ' ';
    vid[offset+3] = 0x4F;
    vid[offset+4] = 'K';
    vid[offset+5] = 0x4F;
    vid[offset+6] = 'e';
    vid[offset+7] = 0x4F;
    vid[offset+8] = 'r';
    vid[offset+9] = 0x4F;
    vid[offset+10] = 'n';
    vid[offset+11] = 0x4F;
    vid[offset+12] = 'e';
    vid[offset+13] = 0x4F;
    vid[offset+14] = 'l';
    vid[offset+15] = 0x4F;
    vid[offset+16] = ' ';
    vid[offset+17] = 0x4F;
    vid[offset+18] = 'O';
    vid[offset+19] = 0x4F;
    vid[offset+20] = 'K';
    vid[offset+21] = 0x4F;
    vid[offset+22] = '*';
    vid[offset+23] = 0x4F;

    /* Kernel never returns — it would have nowhere to go */
    while (1) {}
}

/* ---- Helper Functions ---- */

/* Calculate string length */
int strlen(const char *s) {
    int len = 0;
    while (s[len]) len++;
    return len;
}

/* Get video memory offset for (col, row) */
static int get_offset(int col, int row) {
    return 2 * (row * VGA_WIDTH + col);
}

/* Print a character at (col, row) with attribute byte */
static void print_char(char c, int col, int row, char attr) {
    char *vidmem = VIDEO_MEMORY;
    int offset = get_offset(col, row);
    vidmem[offset]   = c;
    vidmem[offset+1] = attr;
}

/* Print a null-terminated string starting at (col, row) */
void print_at(const char *msg, int col, int row) {
    int i = 0;
    while (msg[i]) {
        print_char(msg[i], col + i, row, WHITE_ON_BLACK);
        i++;
    }
}

/* Clear the entire screen (fill with spaces) */
void clear_screen(void) {
    char *vidmem = VIDEO_MEMORY;
    int i;
    for (i = 0; i < VGA_WIDTH * VGA_HEIGHT * 2; i += 2) {
        vidmem[i]   = ' ';
        vidmem[i+1] = WHITE_ON_BLACK;
    }
}

/* Print at current cursor position (simplified: uses row 24 as log row) */
void print(const char *msg) {
    print_at(msg, 0, 24);
}
