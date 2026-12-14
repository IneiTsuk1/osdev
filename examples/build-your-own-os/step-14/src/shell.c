#include <stdint.h>
#include "shell.h"
#include "keyboard.h"
#include "console.h"
#include "print.h"
#include "string.h"
#include "timer.h"
#include "pmm.h"
#include "io.h"
#include "pci.h"

#define LINE_MAX 80

/* Read one line, showing each key as it is typed. Backspace removes a character. */
static void read_line(char *line) {
    size_t length = 0;
    for (;;) {
        char c = keyboard_getchar();
        if (c == '\n') {
            kprintf("\n");
            line[length] = '\0';
            return;
        }
        if (c == '\b') {
            if (length > 0) {
                length--;
                kprintf("\b \b");   /* back, overwrite with a space, back again */
            }
            continue;
        }
        if (c >= ' ' && length < LINE_MAX - 1) {
            line[length++] = c;
            kprintf("%c", c);
        }
    }
}

static void reboot(void) {
    /* Ask the keyboard controller to pulse the CPU's reset line. */
    while (inb(0x64) & 2) { }
    outb(0x64, 0xFE);
    for (;;) __asm__ volatile ("hlt");
}

static void run(const char *line) {
    if (strcmp(line, "") == 0) {
        return;
    } else if (strcmp(line, "help") == 0) {
        kprintf("Commands: help, clear, echo TEXT, uptime, mem, lspci, reboot\n");
    } else if (strcmp(line, "clear") == 0) {
        console_clear();
    } else if (strncmp(line, "echo ", 5) == 0) {
        kprintf("%s\n", line + 5);
    } else if (strcmp(line, "uptime") == 0) {
        uint64_t t = timer_ticks();
        kprintf("Up for %lu.%02lu seconds\n", t / 100, t % 100);
    } else if (strcmp(line, "mem") == 0) {
        kprintf("%lu KiB of RAM free\n", pmm_free_frames() * 4);
    } else if (strcmp(line, "lspci") == 0) {
        pci_list();
    } else if (strcmp(line, "reboot") == 0) {
        reboot();
    } else {
        kprintf("Unknown command: %s (type help)\n", line);
    }
}

void shell_run(void) {
    char line[LINE_MAX];
    kprintf("\nType help and press Enter.\n");
    for (;;) {
        kprintf("> ");
        read_line(line);
        run(line);
    }
}
