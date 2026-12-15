/* Commands for files and directories. */
#include <stdint.h>
#include "shell.h"
#include "print.h"
#include "string.h"
#include "vfs.h"
#include "heap.h"
#include "line.h"
#include "path.h"
#include "rtc.h"
#include "console.h"

/* ---- Where am I? -------------------------------------------------------- */

static char previous_dir[PATH_MAX] = "/";       /* for "cd -" */

static void cmd_pwd(int argc, char **argv) {
    (void)argc; (void)argv;
    kprintf("%s\n", shell_cwd());
}

static void cmd_cd(int argc, char **argv) {
    const char *target = argc > 1 ? argv[1] : "~";      /* no argument: go home */
    char path[PATH_MAX];
    if (strcmp(target, "-") == 0) {
        memcpy(path, previous_dir, sizeof(path));
        kprintf("%s\n", path);                           /* "cd -" says where it went */
    } else if (!shell_path(target, path)) {
        return;
    }
    struct vfs_node dir;
    if (!vfs_find(path, &dir) || !dir.is_directory) {
        kprintf("cd: no such directory: %s\n", target);
        return;
    }
    memcpy(previous_dir, shell_cwd(), strlen(shell_cwd()) + 1);
    shell_set_cwd(path);
}

static void cmd_mounts(int argc, char **argv) {
    (void)argc; (void)argv;
    vfs_list_mounts();
}

/* ---- ls ----------------------------------------------------------------- */

/* The entries of one directory, gathered so they can be sorted. */
struct listing {
    struct vfs_node *entries;
    int count, capacity;
    bool all;                                    /* -a: hidden names too */
};

static bool add_entry(struct listing *l, const struct vfs_node *entry) {
    if (l->count == l->capacity) {               /* full: make room for twice as many */
        int capacity = l->capacity ? l->capacity * 2 : 16;
        struct vfs_node *bigger = kmalloc(capacity * sizeof(struct vfs_node));
        if (bigger == NULL) return false;
        memcpy(bigger, l->entries, l->count * sizeof(struct vfs_node));
        kfree(l->entries);
        l->entries = bigger;
        l->capacity = capacity;
    }
    l->entries[l->count++] = *entry;
    return true;
}

static bool collect(const struct vfs_node *entry, void *context) {
    struct listing *l = context;
    if (entry->name[0] == '.' && !l->all) return true;   /* hidden: skip */
    return add_entry(l, entry);
}

/* "drwxr-xr-x" from a mode. */
static void mode_string(uint16_t mode, char *out) {
    out[0] = (mode & 0xF000) == 0x4000 ? 'd' : '-';
    const char *letters = "rwxrwxrwx";
    for (int i = 0; i < 9; i++) out[1 + i] = (mode & (0400 >> i)) ? letters[i] : '-';
    out[10] = '\0';
}

static void print_long(const struct vfs_node *e) {
    char mode[11];
    mode_string(e->mode, mode);
    struct date_time t;
    unix_to_date(e->mtime, &t);
    kprintf("%s %2u %8lu %d-%02d-%02d %02d:%02d  %s%s\n", mode, e->links, e->size,
            t.year, t.month, t.day, t.hour, t.minute, e->name, e->is_directory ? "/" : "");
}

static void cmd_ls(int argc, char **argv) {
    bool all = false, long_format = false, reverse = false;
    const char *target = ".";
    for (int i = 1; i < argc; i++) {
        if (argv[i][0] == '-' && argv[i][1] != '\0') {        /* flags, such as -la */
            for (const char *f = argv[i] + 1; *f; f++) {
                if (*f == 'a') all = true;
                else if (*f == 'l') long_format = true;
                else if (*f == 'r') reverse = true;
                else {
                    kprintf("ls: unknown option -%c\n", *f);
                    shell_usage(argv[0]);
                    return;
                }
            }
        } else {
            target = argv[i];
        }
    }
    char path[PATH_MAX];
    if (!shell_path(target, path)) return;
    struct vfs_node node;
    if (!vfs_find(path, &node)) {
        kprintf("ls: no such file or directory: %s\n", target);
        return;
    }

    struct listing l = { NULL, 0, 0, all };
    if (!node.is_directory) {
        add_entry(&l, &node);                    /* ls FILE shows just that file */
    } else {
        if (all) {                               /* -a also shows "." and ".." */
            struct vfs_node dot = node, dotdot;
            memcpy(dot.name, ".", 2);
            add_entry(&l, &dot);
            char parent[PATH_MAX];
            if (path_resolve(path, "..", parent) && vfs_find(parent, &dotdot)) {
                memcpy(dotdot.name, "..", 3);
                add_entry(&l, &dotdot);
            }
        }
        vfs_list(path, collect, &l);
    }

    /* Sort by name (insertion sort: fine for a few hundred entries). */
    for (int i = 1; i < l.count; i++) {
        struct vfs_node e = l.entries[i];
        int j = i - 1;
        while (j >= 0 && (strcmp(l.entries[j].name, e.name) > 0) != reverse) {
            l.entries[j + 1] = l.entries[j];
            j--;
        }
        l.entries[j + 1] = e;
    }

    if (long_format) {
        for (int i = 0; i < l.count; i++) print_long(&l.entries[i]);
    } else {
        /* Names across the screen, as many as fit on each line. */
        size_t width = console_columns(), used = 0;
        for (int i = 0; i < l.count; i++) {
            size_t n = strlen(l.entries[i].name) + (l.entries[i].is_directory ? 1 : 0) + 2;
            if (used > 0 && used + n > width) {
                kprintf("\n");
                used = 0;
            }
            kprintf("%s%s  ", l.entries[i].name, l.entries[i].is_directory ? "/" : "");
            used += n;
        }
        if (used > 0) kprintf("\n");
    }
    kfree(l.entries);
}

/* ---- Reading and writing files ------------------------------------------ */

static void cmd_cat(int argc, char **argv) {
    if (argc < 2) {
        shell_usage(argv[0]);
        return;
    }
    for (int i = 1; i < argc; i++) {             /* cat A B prints A, then B */
        char path[PATH_MAX];
        struct vfs_node file;
        if (!shell_path(argv[i], path)) continue;
        if (!vfs_find(path, &file) || file.is_directory) {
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
    char path[PATH_MAX];
    if (!shell_path(argv[1], path)) return;
    char text[LINE_MAX];
    shell_join(argc, argv, 2, text, sizeof(text));

    struct vfs_node file;
    if (!vfs_find(path, &file)) {
        if (!vfs_create(path, false, &file)) {
            kprintf("Could not create %s\n", argv[1]);
            return;
        }
    } else if (file.is_directory) {
        kprintf("%s is a directory\n", argv[1]);
        return;
    } else if (!append && !vfs_truncate(&file)) {
        kprintf("Could not change %s (read-only?)\n", argv[1]);
        return;
    }
    uint64_t offset = append ? file.size : 0;
    size_t text_length = strlen(text);
    if (vfs_write(&file, offset, text, text_length) != (int64_t)text_length ||
        vfs_write(&file, offset + text_length, "\n", 1) != 1) {
        kprintf("Could not write to %s\n", argv[1]);
        return;
    }
    kprintf("%s is now %lu bytes\n", argv[1], file.size);
}

static void cmd_save(int argc, char **argv) {
    save_text(argc, argv, false);
}

static void cmd_append(int argc, char **argv) {
    save_text(argc, argv, true);
}

/* touch: make an empty file, or mark an existing one as changed now. */
static void cmd_touch(int argc, char **argv) {
    if (argc < 2) {
        shell_usage(argv[0]);
        return;
    }
    for (int i = 1; i < argc; i++) {
        char path[PATH_MAX];
        struct vfs_node file;
        if (!shell_path(argv[i], path)) continue;
        if (!vfs_find(path, &file)) {
            if (!vfs_create(path, false, &file)) kprintf("touch: could not create %s\n", argv[i]);
        } else if (file.is_directory || vfs_write(&file, file.size, "", 0) < 0) {
            /* Writing 0 bytes at the end changes nothing but the time. */
            kprintf("touch: could not change %s\n", argv[i]);
        }
    }
}

static void cmd_mkdir(int argc, char **argv) {
    if (argc < 2) {
        shell_usage(argv[0]);
        return;
    }
    for (int i = 1; i < argc; i++) {
        char path[PATH_MAX];
        struct vfs_node dir;
        if (shell_path(argv[i], path) && !vfs_create(path, true, &dir)) {
            kprintf("mkdir: could not make %s\n", argv[i]);
        }
    }
}

static void cmd_rm(int argc, char **argv) {
    if (argc < 2) {
        shell_usage(argv[0]);
        return;
    }
    for (int i = 1; i < argc; i++) {
        char path[PATH_MAX];
        if (shell_path(argv[i], path) && !vfs_remove(path)) {
            kprintf("rm: could not remove %s (missing, read-only, or a directory that is not empty)\n",
                    argv[i]);
        }
    }
}

const struct command file_commands[] = {
    { "pwd",    "pwd",               "show the working directory",               NEEDS_FILES, cmd_pwd },
    { "cd",     "cd [DIR | ~ | .. | -]", "change the working directory",        NEEDS_FILES, cmd_cd },
    { "mounts", "mounts",            "list the mounted file systems",            NEEDS_FILES, cmd_mounts },
    { "ls",     "ls [-alr] [PATH]",  "list a directory (-a hidden, -l long, -r reverse)", NEEDS_FILES, cmd_ls },
    { "cat",    "cat FILE...",       "print files",                              NEEDS_FILES, cmd_cat },
    { "save",   "save FILE TEXT",    "make FILE hold one line, TEXT",            NEEDS_FILES, cmd_save },
    { "append", "append FILE TEXT",  "add a line of TEXT to the end of FILE",    NEEDS_FILES, cmd_append },
    { "touch",  "touch FILE...",     "make empty files, or update their time",   NEEDS_FILES, cmd_touch },
    { "mkdir",  "mkdir DIR...",      "make directories",                         NEEDS_FILES, cmd_mkdir },
    { "rm",     "rm PATH...",        "remove files or empty directories",        NEEDS_FILES, cmd_rm },
    { NULL, NULL, NULL, NEEDS_FILES, NULL },
};
