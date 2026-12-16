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
#include "vfs.h"
#include "heap.h"
#include "thread.h"
#include "lock.h"
#include "user.h"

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

/* Show one sector of disk 0: 16 bytes per line in hex, then the same bytes as text. */
static void show_sector(uint32_t lba) {
    uint8_t data[SECTOR_SIZE];
    if (!ata_read(ATA_MASTER, lba, 1, data)) {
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
    struct vfs_node file;
    if (!vfs_find(path, &file) || file.is_directory) {
        kprintf("No such file: %s\n", path);
        return;
    }
    uint8_t *data = vfs_read_file(&file);
    if (data == NULL) {
        kprintf("Could not read %s\n", path);
        return;
    }
    kprintf("%s", (char *)data);
    if (file.size > 0 && data[file.size - 1] != '\n') kprintf("\n");
    kfree(data);
}

/* Print one directory entry: called by vfs_list for each one. */
static bool print_entry(const struct vfs_node *entry, void *context) {
    (void)context;
    if (entry->is_directory) kprintf("  %s/\n", entry->name);
    else kprintf("  %s  (%lu bytes)\n", entry->name, entry->size);
    return true;
}

static void list_directory(const char *path) {
    if (!vfs_list(path, print_entry, NULL)) kprintf("No such directory: %s\n", path);
}

/* "save FILE TEXT" and "append FILE TEXT": put a line of text in a file,
   making the file if it does not exist. */
static void save_text(const char *args, bool append) {
    /* Split "notes.txt hello there" at the first space. */
    char path[LINE_MAX];
    size_t length = 0;
    while (args[length] != '\0' && args[length] != ' ') length++;
    if (args[length] != ' ' || length == 0) {
        kprintf("Usage: %s FILE TEXT\n", append ? "append" : "save");
        return;
    }
    memcpy(path, args, length);
    path[length] = '\0';
    const char *text = args + length + 1;

    struct vfs_node file;
    if (!vfs_find(path, &file)) {
        if (!vfs_create(path, false, &file)) {
            kprintf("Could not create %s\n", path);
            return;
        }
    } else if (file.is_directory) {
        kprintf("%s is a directory\n", path);
        return;
    } else if (!append && !vfs_truncate(&file)) {
        kprintf("Could not change %s (read-only?)\n", path);
        return;
    }
    uint64_t offset = append ? file.size : 0;
    size_t text_length = strlen(text);
    if (vfs_write(&file, offset, text, text_length) != (int64_t)text_length ||
        vfs_write(&file, offset + text_length, "\n", 1) != 1) {
        kprintf("Could not write to %s\n", path);
        return;
    }
    kprintf("%s is now %lu bytes\n", path, file.size);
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

/* The race demo: two threads add 1 to the same counter many times. */
#define RACE_ROUNDS 20000000
static volatile uint64_t race_counter;
static int race_finished;
static bool race_use_lock;
static struct lock race_lock;      /* protects race_counter      */
static struct lock finish_lock;    /* protects race_finished     */

static void race_worker(void *arg) {
    (void)arg;
    for (int i = 0; i < RACE_ROUNDS; i++) {
        if (race_use_lock) lock_acquire(&race_lock);
        uint64_t value = race_counter;   /* 1. read   */
        value = value + 1;               /* 2. change */
        for (volatile int j = 0; j < 5; j++) { }   /* pretend the change takes some work */
        race_counter = value;            /* 3. write  */
        if (race_use_lock) lock_release(&race_lock);
    }
    lock_acquire(&finish_lock);
    bool last_one = ++race_finished == 2;
    lock_release(&finish_lock);
    if (last_one) {
        kprintf("\n[race] counter = %lu, expected %u%s\n", race_counter, 2 * RACE_ROUNDS,
                race_counter == 2 * RACE_ROUNDS ? " (correct)" : " (updates were lost!)");
    }
}

static void start_race(bool use_lock) {
    race_counter = 0;
    race_finished = 0;
    race_use_lock = use_lock;
    thread_create("race", race_worker, NULL);
    thread_create("race", race_worker, NULL);
    kprintf("Two threads are each adding 1 to a counter %u times%s.\n",
            RACE_ROUNDS, use_lock ? ", with a lock" : "");
}

/* Load a program from the disk and run it in user mode. `command` is the
   program's path, then optionally a space and its arguments. If `wait` is
   true, wait until it ends; otherwise it runs in the background. */
static void run_program(const char *command, bool wait) {
    /* "/bin/cat /readme.txt": the path ends at the first space. */
    char path[LINE_MAX];
    size_t length = 0;
    while (command[length] != '\0' && command[length] != ' ') length++;
    memcpy(path, command, length);
    path[length] = '\0';
    const char *args = command[length] == ' ' ? command + length + 1 : "";

    struct vfs_node file;
    if (!vfs_find(path, &file) || file.is_directory) {
        kprintf("No such program: %s\n", path);
        return;
    }
    uint8_t *data = vfs_read_file(&file);
    if (data == NULL) {
        kprintf("Could not read %s\n", path);
        return;
    }
    int id = user_run_program(file.name, data, file.size, args);
    kfree(data);                    /* the program has been copied into place */
    if (id < 0) {
        kprintf("Could not start %s\n", path);
        return;
    }
    if (!wait) {
        kprintf("Started %s as thread %d\n", file.name, id);
        return;
    }
    while (thread_exists(id)) {     /* wait for it, without using the CPU */
        thread_sleep(20);
    }
}

/* Put `text` at the start of sector `lba` of disk 0, and zeros after it. */
static void write_sector(uint32_t lba, const char *text) {
    uint8_t data[SECTOR_SIZE] = {0};
    for (int i = 0; text[i] != '\0' && i < SECTOR_SIZE; i++) data[i] = text[i];
    if (ata_write(ATA_MASTER, lba, 1, data)) kprintf("Wrote sector %u\n", lba);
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
        kprintf("Commands: help, clear, echo TEXT, uptime, mem, lspci, disk,\n          sector N, write N TEXT, mounts, ls [DIR], cat FILE,\n          save FILE TEXT, append FILE TEXT, mkdir DIR, rm PATH,\n          ps, spawn, sleep N, race, race lock,\n          run FILE [ARGS], start FILE [ARGS], reboot\n");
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
        if (!disk_ready) kprintf("No disk.\n");
        for (int d = ATA_MASTER; d <= ATA_SLAVE; d++) {
            if (ata_present(d)) kprintf("Disk %d: %s, %lu sectors (%lu MiB)\n", d, ata_model(d),
                                        ata_sector_count(d), ata_sector_count(d) / 2048);
        }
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
        else list_directory(line[2] ? line + 3 : "/");
    } else if (strncmp(line, "save ", 5) == 0) {
        if (!files_ready) kprintf("No file system.\n");
        else save_text(line + 5, false);
    } else if (strncmp(line, "append ", 7) == 0) {
        if (!files_ready) kprintf("No file system.\n");
        else save_text(line + 7, true);
    } else if (strncmp(line, "mkdir ", 6) == 0) {
        struct vfs_node dir;
        if (!files_ready) kprintf("No file system.\n");
        else if (!vfs_create(line + 6, true, &dir)) kprintf("Could not make %s\n", line + 6);
    } else if (strncmp(line, "rm ", 3) == 0) {
        if (!files_ready) kprintf("No file system.\n");
        else if (!vfs_remove(line + 3)) kprintf("Could not remove %s (missing, read-only, or a directory that is not empty)\n", line + 3);
    } else if (strcmp(line, "mounts") == 0) {
        vfs_list_mounts();
    } else if (strncmp(line, "cat ", 4) == 0) {
        if (!files_ready) kprintf("No file system.\n");
        else cat_file(line + 4);
    } else if (strcmp(line, "ps") == 0) {
        thread_list();
    } else if (strcmp(line, "spawn") == 0) {
        struct thread *t = thread_create("primes", count_primes, NULL);
        if (t) kprintf("Started thread %d\n", t->id);
        else kprintf("Out of memory\n");
    } else if (strncmp(line, "sleep ", 6) == 0) {
        const char *p = line + 6;
        uint32_t seconds;
        if (!parse_number(&p, &seconds)) kprintf("Usage: sleep N\n");
        else thread_sleep(seconds * 1000);
    } else if (strcmp(line, "race") == 0) {
        start_race(false);
    } else if (strcmp(line, "race lock") == 0) {
        start_race(true);
    } else if (strncmp(line, "run ", 4) == 0) {
        if (!files_ready) kprintf("No file system.\n");
        else run_program(line + 4, true);
    } else if (strncmp(line, "start ", 6) == 0) {
        if (!files_ready) kprintf("No file system.\n");
        else run_program(line + 6, false);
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
