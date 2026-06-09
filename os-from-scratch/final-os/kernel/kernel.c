/* ============================================================
 * final-os/kernel/kernel.c
 * SimpleOS — Main Kernel
 *
 * Integrates all subsystems:
 *   - Screen driver (VGA text mode)
 *   - IDT + PIC (interrupt handling)
 *   - PIT Timer
 *   - PS/2 Keyboard
 *   - ATA Disk
 *   - Simple Filesystem (SFS)
 *   - Process Scheduler (Round-Robin)
 *   - Interactive Shell
 * ============================================================ */

#include "util.h"
#include "../drivers/screen/screen.h"
#include "../drivers/low_level.h"
#include "../drivers/interrupts.h"
#include "../drivers/timer.h"
#include "../drivers/keyboard/keyboard.h"
#include "../drivers/disk/ata.h"
#include "../filesystem/fs.h"
#include "../processes/process.h"

/* ================================================================
 * SHELL
 * ================================================================ */

#define SHELL_BUF  128

static void print_banner(void) {
    print_colour(
        "\n"
        "  ███████╗██╗███╗   ███╗██████╗ ██╗     ███████╗ ██████╗ ███████╗\n"
        "  ██╔════╝██║████╗ ████║██╔══██╗██║     ██╔════╝██╔═══██╗██╔════╝\n"
        "  ███████╗██║██╔████╔██║██████╔╝██║     █████╗  ██║   ██║███████╗\n"
        "  ╚════██║██║██║╚██╔╝██║██╔═══╝ ██║     ██╔══╝  ██║   ██║╚════██║\n"
        "  ███████║██║██║ ╚═╝ ██║██║     ███████╗███████╗╚██████╔╝███████║\n"
        "  ╚══════╝╚═╝╚═╝     ╚═╝╚═╝     ╚══════╝╚══════╝ ╚═════╝ ╚══════╝\n"
        "\n",
        CYAN_ON_BLACK
    );
    print_colour("  SimpleOS v1.0  |  32-bit Protected Mode  |  x86\n\n",
                 YELLOW_ON_BLACK);
}

static void print_help(void) {
    print("\n");
    print_colour("  Available commands:\n", YELLOW_ON_BLACK);
    print("    help      — show this help\n");
    print("    clear     — clear the screen\n");
    print("    about     — about this OS\n");
    print("    uptime    — system uptime in ticks\n");
    print("    ps        — list processes\n");
    print("    ls        — list files\n");
    print("    cat <f>   — print file contents\n");
    print("    write <f> — write text to file\n");
    print("    rm <f>    — delete file\n");
    print("    format    — format filesystem (WARNING: wipes disk!)\n");
    print("    halt      — halt the CPU\n");
    print("    mem       — show memory info\n");
    print("    reboot    — reset the machine\n");
    print("\n");
}

static void cmd_about(void) {
    print("\n");
    print_colour("  SimpleOS\n", GREEN_ON_BLACK);
    print("  A minimal x86 OS written from scratch.\n");
    print("  Based on 'Writing a Simple Operating System from Scratch'\n");
    print("  by Nick Blundell (University of Birmingham).\n\n");
    print("  Features:\n");
    print("    * 32-bit Protected Mode (GDT)\n");
    print("    * VGA Text Driver (80x25, hardware cursor)\n");
    print("    * IDT + PIC + IRQ handling\n");
    print("    * PIT Timer (1000 Hz)\n");
    print("    * PS/2 Keyboard (scan code → ASCII)\n");
    print("    * ATA PIO Disk Driver\n");
    print("    * Simple Flat Filesystem (SFS)\n");
    print("    * Round-Robin Process Scheduler\n");
    print("    * Interactive Shell\n\n");
}

static void cmd_ls(void) {
    fs_list();
}

static void cmd_cat(const char *filename) {
    if (!filename || filename[0] == '\0') {
        print("Usage: cat <filename>\n");
        return;
    }
    char buf[512];
    int n = fs_read(filename, buf, 511);
    if (n < 0) return;
    buf[n] = '\0';
    print("\n--- ");
    print((char*)filename);
    print(" ---\n");
    print(buf);
    print("\n---------\n");
}

static void cmd_write(const char *filename) {
    if (!filename || filename[0] == '\0') {
        print("Usage: write <filename>\n");
        return;
    }
    print("Enter text (press Enter to save):\n> ");
    char buf[512];
    kb_readline(buf, 511);
    int len = str_len(buf);
    /* Add newline */
    buf[len] = '\n';
    buf[len+1] = '\0';
    if (fs_write(filename, buf, len+1) >= 0) {
        print("Saved '");
        print((char*)filename);
        print("' (");
        kprint_int(len+1);
        print(" bytes)\n");
    }
}

static void cmd_rm(const char *filename) {
    if (!filename || filename[0] == '\0') {
        print("Usage: rm <filename>\n");
        return;
    }
    fs_delete(filename);
}

static void cmd_mem(void) {
    print("\n  Memory Map (simplified):\n");
    print("  0x00000 - 0x003FF   Interrupt Vector Table (1 KB)\n");
    print("  0x00400 - 0x004FF   BIOS Data Area (256 B)\n");
    print("  0x00500 - 0x07BFF   Free (30 KB)\n");
    print("  0x07C00 - 0x07DFF   Boot Sector (512 B)\n");
    print("  0x07E00 - 0x0FFFF   Stack + free\n");
    print("  0x01000 - 0x0FFFF   Kernel (loaded here)\n");
    print("  0x90000 - 0x9FFFF   Process stacks\n");
    print("  0xA0000 - 0xBFFFF   Video Memory (VGA)\n");
    print("  0xC0000 - 0xFFFFF   BIOS ROM\n\n");
}

static void cmd_reboot(void) {
    print("Rebooting...\n");
    /* Trigger a triple fault — simplest reboot method */
    unsigned char buf[6] = {0};
    __asm__("lidt (%0)" : : "r"(buf));
    __asm__("int $0");
}

/* ---- Parse and dispatch commands ---- */
static void process_command(char *input) {
    if (!input || input[0] == '\0') return;

    /* Split command and argument at first space */
    char cmd[32];
    char arg[96];
    int i = 0, j = 0;

    /* Extract command word */
    while (input[i] && input[i] != ' ' && i < 31) {
        cmd[i] = input[i]; i++;
    }
    cmd[i] = '\0';

    /* Skip spaces */
    while (input[i] == ' ') i++;

    /* Extract argument */
    while (input[i] && j < 95) { arg[j++] = input[i++]; }
    arg[j] = '\0';

    /* Dispatch */
    if      (str_cmp(cmd, "help")   == 0) print_help();
    else if (str_cmp(cmd, "clear")  == 0) clear_screen();
    else if (str_cmp(cmd, "about")  == 0) cmd_about();
    else if (str_cmp(cmd, "uptime") == 0) {
        print("Uptime: "); kprint_int(get_tick()); print(" ticks\n");
    }
    else if (str_cmp(cmd, "ps")     == 0) list_processes();
    else if (str_cmp(cmd, "ls")     == 0) cmd_ls();
    else if (str_cmp(cmd, "cat")    == 0) cmd_cat(arg);
    else if (str_cmp(cmd, "write")  == 0) cmd_write(arg);
    else if (str_cmp(cmd, "rm")     == 0) cmd_rm(arg);
    else if (str_cmp(cmd, "format") == 0) {
        print("WARNING: This will erase all files. Are you sure? (y/N): ");
        char c = kb_read();
        print("\n");
        if (c == 'y' || c == 'Y') fs_format();
        else print("Cancelled.\n");
    }
    else if (str_cmp(cmd, "mem")    == 0) cmd_mem();
    else if (str_cmp(cmd, "halt")   == 0) {
        print("CPU halted.\n");
        __asm__("cli; hlt");
    }
    else if (str_cmp(cmd, "reboot") == 0) cmd_reboot();
    else {
        print("Unknown command: '");
        print(cmd);
        print("'. Type 'help' for commands.\n");
    }
}

/* ================================================================
 * DEMO PROCESSES (background tasks to show multitasking)
 * ================================================================ */

static void background_task_a(void) {
    /* This runs as a background process — does nothing visible,
     * just demonstrates that the scheduler is switching.         */
    unsigned int last = 0;
    while (1) {
        unsigned int now = get_tick();
        if (now - last >= 5000) {  /* Every 5 seconds */
            last = now;
            /* Could log to a file, check hardware, etc. */
        }
        /* Yield to other processes by letting the timer preempt us */
    }
}

/* ================================================================
 * KERNEL MAIN
 * ================================================================ */

void kernel_main(void) {
    /* 1. Screen (must be first — we need print() for everything else) */
    clear_screen();

    /* 2. IDT + PIC remapping + enable interrupts */
    init_idt();

    /* 3. Timer (1000 Hz = 1ms ticks) */
    init_timer(1000);

    /* 4. Keyboard */
    init_keyboard();

    /* 5. Disk */
    init_ata();

    /* 6. Filesystem */
    if (fs_mount() < 0) {
        print("[FS] No valid filesystem found. Formatting...\n");
        fs_format();
    }

    /* 7. Scheduler */
    init_scheduler();

    /* 8. Create background process */
    create_process(background_task_a, "idle");

    /* 9. Print banner */
    clear_screen();
    print_banner();

    print_colour("  System ready. Type 'help' for commands.\n\n",
                 GREEN_ON_BLACK);

    /* ---- Interactive Shell ---- */
    char input[SHELL_BUF];
    while (1) {
        /* Print prompt with current tick for "live" feel */
        print_colour("SimpleOS", CYAN_ON_BLACK);
        print_colour("> ", YELLOW_ON_BLACK);

        /* Read a line from keyboard (echoes to screen) */
        kb_readline(input, SHELL_BUF);

        /* Execute the command */
        process_command(input);
    }
}
