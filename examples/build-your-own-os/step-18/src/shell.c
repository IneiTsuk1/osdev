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
#include "ata.h"
#include "fat.h"
#include "heap.h"
#include "thread.h"

#define LINE_MAX 80

static bool disk_ready;
static bool files_ready;

/* Read a decimal number from the start of `text`. Moves `text` past it. */
static bool parse_number(const char **text, uint32_t *out) {
    const char *p = *text;
    if (*p < '0' || *p > '9') return false;
    uint32_t value = 0;
    while (*p >= '0' && *p <= '9') value = value * 10 + (*p++ - '0');
    *out = value;
    *text = p;
    return true;
}

/* Show one sector: 16 bytes per line in hex, then the same bytes as text. */
static void show_sector(uint32_t lba) {
    uint8_t data[SECTOR_SIZE];
    if (!ata_read(lba, 1, data)) {
        kprintf("Could not read sector %u\n", lba);
        return;
    }
    for (int row = 0; row < SECTOR_SIZE; row += 16) {
        kprintf("%03x: ", row);
        for (int i = 0; i < 16; i++) kprintf("%02x ", data[row + i]);
        for (int i = 0; i < 16; i++) {
            char c = data[row + i];
            kprintf("%c", (c >= ' ' && c <= '~') ? c : '.');
        }
        kprintf("\n");
    }
}

/* Print a text file. */
static void cat_file(const char *path) {
    struct fat_entry file;
    if (!fat_find(path, &file) || file.is_directory) {
        kprintf("No such file: %s\n", path);
        return;
    }
    uint8_t *data = fat_read_file(&file);
    if (data == NULL) {
        kprintf("Could not read %s\n", path);
        return;
    }
    kprintf("%s", (char *)data);
    if (file.size > 0 && data[file.size - 1] != '\n') kprintf("\n");
    kfree(data);
}

/* A slow job for a background thread: count the primes below 3000000. */
static void count_primes(void *arg) {
    (void)arg;
    uint64_t start = timer_ticks();
    uint32_t count = 0;
    for (uint32_t n = 2; n < 3000000; n++) {
        bool prime = true;
        for (uint32_t d = 2; d * d <= n; d++) {
            if (n % d == 0) { prime = false; break; }
        }
        if (prime) count++;
    }
    uint64_t took = timer_ticks() - start;
    kprintf("\n[primes] %u primes below 3000000, took %lu.%02lu s\n", count, took / 100, took % 100);
}

/* Put `text` at the start of sector `lba`, and zeros after it. */
static void write_sector(uint32_t lba, const char *text) {
    uint8_t data[SECTOR_SIZE] = {0};
    for (int i = 0; text[i] != '\0' && i < SECTOR_SIZE; i++) data[i] = text[i];
    if (ata_write(lba, 1, data)) kprintf("Wrote sector %u\n", lba);
    else kprintf("Could not write sector %u\n", lba);
}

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
        kprintf("Commands: help, clear, echo TEXT, uptime, mem, lspci, disk,\n          sector N, write N TEXT, ls [DIR], cat FILE, ps, spawn, reboot\n");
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
    } else if (strcmp(line, "disk") == 0) {
        if (disk_ready) kprintf("%s, %lu sectors (%lu MiB)\n", ata_model(),
                                ata_sector_count(), ata_sector_count() / 2048);
        else kprintf("No disk.\n");
    } else if (strncmp(line, "sector ", 7) == 0) {
        const char *p = line + 7;
        uint32_t lba;
        if (!disk_ready) kprintf("No disk.\n");
        else if (!parse_number(&p, &lba)) kprintf("Usage: sector N\n");
        else show_sector(lba);
    } else if (strncmp(line, "write ", 6) == 0) {
        const char *p = line + 6;
        uint32_t lba;
        if (!disk_ready) kprintf("No disk.\n");
        else if (!parse_number(&p, &lba) || *p != ' ') kprintf("Usage: write N TEXT\n");
        else write_sector(lba, p + 1);
    } else if (strcmp(line, "ls") == 0 || strncmp(line, "ls ", 3) == 0) {
        if (!files_ready) kprintf("No file system.\n");
        else fat_list(line[2] ? line + 3 : "/");
    } else if (strncmp(line, "cat ", 4) == 0) {
        if (!files_ready) kprintf("No file system.\n");
        else cat_file(line + 4);
    } else if (strcmp(line, "ps") == 0) {
        thread_list();
    } else if (strcmp(line, "spawn") == 0) {
        struct thread *t = thread_create("primes", count_primes, NULL);
        if (t) kprintf("Started thread %d\n", t->id);
        else kprintf("Out of memory\n");
    } else if (strcmp(line, "reboot") == 0) {
        reboot();
    } else {
        kprintf("Unknown command: %s (type help)\n", line);
    }
}

void shell_run(bool have_disk, bool have_files) {
    char line[LINE_MAX];
    disk_ready = have_disk;
    files_ready = have_files;
    kprintf("\nType help and press Enter.\n");
    for (;;) {
        kprintf("> ");
        read_line(line);
        run(line);
    }
}
