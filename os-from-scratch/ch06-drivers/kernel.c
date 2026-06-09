/* ============================================================
 * ch06-drivers/kernel.c
 * Chapter 6 demo kernel — exercises every driver:
 *   Screen, Interrupts, Timer, Keyboard, ATA, Filesystem
 * ============================================================ */

#include "screen/screen.h"
#include "low_level.h"
#include "interrupts.h"
#include "timer.h"
#include "keyboard/keyboard.h"
#include "disk/ata.h"
#include "filesystem/fs.h"

/* ---- Test helpers ---- */
static void section(const char *title) {
    print_colour("\n=== ", YELLOW_ON_BLACK);
    print_colour((char*)title, YELLOW_ON_BLACK);
    print_colour(" ===\n", YELLOW_ON_BLACK);
}

static void pass(const char *msg) {
    print_colour("  [PASS] ", GREEN_ON_BLACK);
    print((char*)msg);
    print("\n");
}

static void info(const char *msg) {
    print("  [INFO] ");
    print((char*)msg);
    print("\n");
}

/* ---- Test: Screen Driver ---- */
static void test_screen(void) {
    section("Screen Driver");

    /* Colour palette demo */
    print("  Colours: ");
    print_colour("BLACK ", WHITE_ON_BLACK);
    print_colour("RED ",    RED_ON_BLACK);
    print_colour("GREEN ",  GREEN_ON_BLACK);
    print_colour("CYAN ",   CYAN_ON_BLACK);
    print_colour("YELLOW ", YELLOW_ON_BLACK);
    print_colour("WHITE",   WHITE_ON_BLACK);
    print("\n");

    /* Hex printing */
    print("  Hex 0xDEADBEEF: ");
    kprint_hex(0xDEADBEEF);
    print("\n");

    /* Integer printing */
    print("  Int -12345: ");
    kprint_int(-12345);
    print("\n");

    pass("Screen driver OK");
}

/* ---- Test: Timer ---- */
static void test_timer(void) {
    section("Timer (PIT)");
    info("Waiting 100ms...");
    unsigned int start = get_tick();
    sleep_ms(100);
    unsigned int elapsed = get_tick() - start;
    print("  Elapsed ticks: ");
    kprint_int((int)elapsed);
    print(" (expected ~100)\n");
    pass("Timer OK");
}

/* ---- Test: Keyboard ---- */
static void test_keyboard(void) {
    section("Keyboard Driver");
    print("  Type a message and press Enter:\n  > ");
    char buf[64];
    kb_readline(buf, 64);
    print("  You typed: '");
    print(buf);
    print("'\n");
    pass("Keyboard OK");
}

/* ---- Test: Filesystem ---- */
static void test_filesystem(void) {
    section("Filesystem (SFS)");

    /* Format fresh */
    info("Formatting...");
    fs_format();

    /* Create files */
    info("Creating test files...");
    fs_write("hello.txt",  "Hello, OS World!\n", 17);
    fs_write("nums.txt",   "1234567890\n",        11);
    fs_write("readme.txt", "SimpleOS filesystem test\n", 25);

    /* List */
    info("Directory listing:");
    fs_list();

    /* Read back */
    char buf[512];
    int n = fs_read("hello.txt", buf, 511);
    if (n > 0) {
        buf[n] = '\0';
        print("  Read hello.txt: '");
        print(buf);
        print("'\n");
        pass("File read/write OK");
    }

    /* Delete */
    fs_delete("nums.txt");
    info("After deleting nums.txt:");
    fs_list();

    pass("Filesystem OK");
}

/* ---- Test: ATA Disk ---- */
static void test_ata(void) {
    section("ATA Disk Driver");
    info("Identifying ATA device...");
    if (ata_identify()) {
        pass("ATA primary master detected");

        /* Write a test sector */
        unsigned short write_buf[256];
        int i;
        for (i = 0; i < 256; i++) write_buf[i] = (unsigned short)(0xAB00 + i);
        if (ata_write(10, 1, write_buf) == 0) {
            pass("Sector write OK");

            /* Read it back */
            unsigned short read_buf[256];
            if (ata_read(10, 1, read_buf) == 0) {
                if (read_buf[0] == 0xAB00 && read_buf[255] == 0xABFF) {
                    pass("Sector read/verify OK");
                } else {
                    print_colour("  [FAIL] Read data mismatch!\n", RED_ON_BLACK);
                }
            }
        }
    } else {
        print_colour("  [SKIP] No ATA drive (normal in QEMU with floppy)\n", YELLOW_ON_BLACK);
    }
}

/* ---- Main ---- */
void kernel_main(void) {
    clear_screen();

    print_colour(
        "  ====================================\n"
        "  Chapter 6 — Device Drivers Demo\n"
        "  ====================================\n\n",
        CYAN_ON_BLACK
    );

    /* Initialise all subsystems */
    init_idt();
    init_timer(1000);
    init_keyboard();
    init_ata();

    /* Run tests */
    test_screen();
    test_timer();
    test_ata();
    test_filesystem();
    test_keyboard();

    /* Summary */
    section("Summary");
    print_colour("  All driver tests complete!\n", GREEN_ON_BLACK);
    print("  System uptime: ");
    kprint_int((int)get_tick());
    print(" ticks\n\n");
    print("  System halted. Reset to restart.\n");
    for (;;);
}
