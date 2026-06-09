/* ch06-drivers/screen/screen.h */
#ifndef SCREEN_H
#define SCREEN_H

/* VGA hardware constants */
#define VIDEO_ADDRESS   0xB8000
#define MAX_ROWS        25
#define MAX_COLS        80

/* Colour attribute bytes (background << 4 | foreground) */
#define WHITE_ON_BLACK  0x0F
#define RED_ON_WHITE    0xF4
#define GREEN_ON_BLACK  0x0A
#define CYAN_ON_BLACK   0x0B
#define RED_ON_BLACK    0x0C
#define YELLOW_ON_BLACK 0x0E
#define WHITE_ON_RED    0x4F
#define WHITE_ON_BLUE   0x1F

/* VGA hardware I/O ports */
#define REG_SCREEN_CTRL 0x3D4
#define REG_SCREEN_DATA 0x3D5

/* Public API */
void clear_screen   (void);
void print          (char *message);
void print_at       (char *message, int col, int row);
void print_colour   (char *message, char attribute);
void kprint_int     (int value);
void kprint_hex     (unsigned int value);
void print_separator(void);

#endif
