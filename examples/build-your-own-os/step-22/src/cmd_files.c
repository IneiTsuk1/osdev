/* Commands for files and directories. */
#include <stdint.h>
#include "shell.h"
#include "print.h"
#include "string.h"
#include "vfs.h"
#include "heap.h"
#include "line.h"

static void cmd_mounts(int argc, char **argv) {
    (void)argc; (void)argv;
    vfs_list_mounts();
}

/* Print one directory entry: called by vfs_list for each one. */
static bool print_entry(const struct vfs_node *entry, void *context) {
    (void)context;
    if (entry->is_directory) kprintf("  %s/\n", entry->name);
    else kprintf("  %s  (%lu bytes)\n", entry->name, entry->size);
    return true;
}

static void cmd_ls(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1] : "/";
    if (!vfs_list(path, print_entry, NULL)) kprintf("ls: no such directory: %s\n", path);
}

static void cmd_cat(int argc, char **argv) {
    if (argc < 2) {
        shell_usage(argv[0]);
        return;
    }
    for (int i = 1; i < argc; i++) {             /* cat A B prints A, then B */
        struct vfs_node file;
        if (!vfs_find(argv[i], &file) || file.is_directory) {
            kprintf("cat: no such file: %s\n", argv[i]);
            continue;
        }
        uint8_t *data = vfs_read_file(&file);
        if (data == NULL) {
            kprintf("cat: could not read %s\n", argv[i]);
            continue;
        }
        kprintf("%s", (char *)data);
        if (file.size > 0 && data[file.size - 1] != '\n') kprintf("\n");
        kfree(data);
    }
}

/* "save FILE TEXT" and "append FILE TEXT": put a line of text in a file,
   making the file if it does not exist. */
static void save_text(int argc, char **argv, bool append) {
    if (argc < 3) {
        shell_usage(argv[0]);
        return;
    }
    const char *path = argv[1];
    char text[LINE_MAX];
    shell_join(argc, argv, 2, text, sizeof(text));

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

static void cmd_save(int argc, char **argv) {
    save_text(argc, argv, false);
}

static void cmd_append(int argc, char **argv) {
    save_text(argc, argv, true);
}

static void cmd_mkdir(int argc, char **argv) {
    if (argc < 2) {
        shell_usage(argv[0]);
        return;
    }
    struct vfs_node dir;
    for (int i = 1; i < argc; i++) {
        if (!vfs_create(argv[i], true, &dir)) kprintf("mkdir: could not make %s\n", argv[i]);
    }
}

static void cmd_rm(int argc, char **argv) {
    if (argc < 2) {
        shell_usage(argv[0]);
        return;
    }
    for (int i = 1; i < argc; i++) {
        if (!vfs_remove(argv[i])) {
            kprintf("rm: could not remove %s (missing, read-only, or a directory that is not empty)\n",
                    argv[i]);
        }
    }
}

const struct command file_commands[] = {
    { "mounts", "mounts",            "list the mounted file systems",            NEEDS_FILES, cmd_mounts },
    { "ls",     "ls [DIR]",          "list a directory",                         NEEDS_FILES, cmd_ls },
    { "cat",    "cat FILE...",       "print files",                              NEEDS_FILES, cmd_cat },
    { "save",   "save FILE TEXT",    "make FILE hold one line, TEXT",            NEEDS_FILES, cmd_save },
    { "append", "append FILE TEXT",  "add a line of TEXT to the end of FILE",    NEEDS_FILES, cmd_append },
    { "mkdir",  "mkdir DIR...",      "make directories",                         NEEDS_FILES, cmd_mkdir },
    { "rm",     "rm PATH...",        "remove files or empty directories",        NEEDS_FILES, cmd_rm },
    { NULL, NULL, NULL, NEEDS_FILES, NULL },
};
