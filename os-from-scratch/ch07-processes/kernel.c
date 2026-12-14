/* ============================================================
 * ch07-processes/kernel.c
 * Chapter 7 demo kernel — Round-Robin process scheduling
 *
 * Demonstrates:
 *   - Creating multiple processes
 *   - Each process runs independently
 *   - Timer preempts and switches between them
 *   - Blocking / unblocking
 *   - Process list
 * ============================================================ */

#include "../ch06-drivers/screen/screen.h"
#include "../ch06-drivers/low_level.h"
#include "../ch06-drivers/interrupts.h"
#include "../ch06-drivers/timer.h"
#include "../ch06-drivers/keyboard/keyboard.h"
#include "process.h"

/* Helpers defined below (prototypes first: implicit declarations are errors under -Werror). */
int str_len_local(const char *s);
void int_to_str(int value, char *buf);

/* ---- Process A: counter ---- */
static void process_a(void) {
    int count = 0;
    while (1) {
        /* Write to a fixed screen position — won't scroll */
        char buf[32];
        int_to_str(count++, buf);
        print_at("Process A count: ", 0, 18);
        print_at(buf, 17, 18);
        print_at("     ", 17 + str_len_local(buf), 18);

        /* Spin a bit so we can see the switching */
        volatile int i;
        for (i = 0; i < 500000; i++);
    }
}

/* ---- Process B: spinner ---- */
static const char spinner[] = {'|', '/', '-', '\\'};
static void process_b(void) {
    int frame = 0;
    while (1) {
        char c[2] = {spinner[frame % 4], '\0'};
        print_at("Process B spinner: ", 0, 19);
        print_at(c, 19, 19);
        frame++;
        volatile int i;
        for (i = 0; i < 300000; i++);
    }
}

/* ---- Process C: uptime display ---- */
static void process_c(void) {
    while (1) {
        char buf[16];
        int_to_str((int)get_tick(), buf);
        print_at("Process C ticks: ", 0, 20);
        print_at(buf, 17, 20);
        print_at("        ", 17 + 8, 20);
        volatile int i;
        for (i = 0; i < 400000; i++);
    }
}

/* Helper (can't include util.c here without more setup) */
int str_len_local(const char *s) {
    int i=0; while(s[i]) i++; return i;
}

void int_to_str(int value, char *buf) {
    if (value == 0) { buf[0]='0'; buf[1]='\0'; return; }
    int i=0; char tmp[12]; int j=0;
    while (value>0) { tmp[j++]='0'+(value%10); value/=10; }
    int k; for(k=j-1;k>=0;k--) buf[i++]=tmp[k];
    buf[i]='\0';
}

/* ---- Main ---- */
void kernel_main(void) {
    clear_screen();

    print_colour(
        "  ====================================\n"
        "  Chapter 7 — Process Scheduler Demo\n"
        "  ====================================\n\n",
        CYAN_ON_BLACK
    );

    /* Initialise required subsystems */
    init_idt();
    init_timer(1000);
    init_keyboard();

    /* Initialise scheduler */
    init_scheduler();

    /* Show intro */
    print("  Creating 3 processes...\n");
    print("  Watch rows 18-20 for each process output.\n");
    print("  Press any key to show process list, ESC to halt.\n\n");

    /* Draw separator */
    int i;
    for (i = 0; i < 80; i++) {
        char dash[2] = {'-', '\0'};
        print_at(dash, i, 17);
    }

    /* Create the demo processes */
    create_process(process_a, "counter");
    create_process(process_b, "spinner");
    create_process(process_c, "uptime");

    /* Main loop: check keyboard */
    while (1) {
        char c = kb_peek();
        if (c) {
            kb_read();   /* consume */
            if (c == 0x1B) {   /* ESC */
                print_at("Halted.                              ", 0, 23);
                __asm__("cli; hlt");
            }
            /* Any other key: show process list at bottom */
            list_processes();
        }
    }
}
