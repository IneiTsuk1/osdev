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
#include "keyboard.h"
#include "match.h"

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

/* ---- Walking directories ------------------------------------------------- */

/* Everything in directory `path` (hidden names too), gathered into memory
   first, so the caller can then change the directory while going through
   it. vfs_list holds the file system lock while it runs, so its callback
   must not call the VFS itself. The caller kfrees l->entries. */
static void gather(const char *path, struct listing *l) {
    *l = (struct listing){ NULL, 0, 0, true };
    vfs_list(path, collect, l);
}

/* The last name in a path: "c.txt" for "/a/b/c.txt". */
static const char *base_name(const char *path) {
    const char *name = path;
    for (const char *p = path; *p; p++) if (*p == '/' && p[1]) name = p + 1;
    return name;
}

/* ---- Reading and writing files ------------------------------------------ */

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

/* Ask a yes-or-no question; true for y. */
static bool confirm(const char *question, const char *name) {
    kprintf("%s %s? (y/n) ", question, name);
    int key = keyboard_getchar();
    kprintf("%c\n", key >= ' ' && key <= '~' ? key : ' ');
    return key == 'y' || key == 'Y';
}

/* Remove `path`, and with `recursive`, everything inside it first. */
static bool remove_path(const char *path, const char *shown, bool recursive, bool ask) {
    struct vfs_node node;
    if (!vfs_find(path, &node)) return false;
    if (node.is_directory) {
        if (!recursive) {
            kprintf("rm: %s is a directory (use rm -r, or rmdir if it is empty)\n", shown);
            return true;                         /* already explained */
        }
        struct listing l;
        gather(path, &l);
        for (int i = 0; i < l.count; i++) {
            char child[PATH_MAX];
            if (path_resolve(path, l.entries[i].name, child)) {
                remove_path(child, child, true, ask);
            }
        }
        kfree(l.entries);
    }
    if (ask && !confirm("rm: remove", shown)) return true;
    if (!vfs_remove(path)) {
        kprintf("rm: could not remove %s\n", shown);
    }
    return true;
}

static void cmd_rm(int argc, char **argv) {
    bool recursive = false, ask = false, force = false;
    int first = 1;
    while (first < argc && argv[first][0] == '-' && argv[first][1]) {
        for (const char *f = argv[first] + 1; *f; f++) {
            if (*f == 'r') recursive = true;
            else if (*f == 'i') ask = true;
            else if (*f == 'f') force = true;     /* no complaints about missing files */
            else { shell_usage(argv[0]); return; }
        }
        first++;
    }
    if (first == argc) {
        shell_usage(argv[0]);
        return;
    }
    for (int i = first; i < argc; i++) {
        char path[PATH_MAX];
        if (!shell_path(argv[i], path)) continue;
        if (strcmp(path, "/") == 0) {
            kprintf("rm: refusing to remove /\n");
            continue;
        }
        if (!remove_path(path, argv[i], recursive, ask) && !force) {
            kprintf("rm: no such file or directory: %s\n", argv[i]);
        }
    }
}

static void cmd_rmdir(int argc, char **argv) {
    if (argc < 2) {
        shell_usage(argv[0]);
        return;
    }
    for (int i = 1; i < argc; i++) {
        char path[PATH_MAX];
        struct vfs_node dir;
        if (!shell_path(argv[i], path)) continue;
        if (!vfs_find(path, &dir) || !dir.is_directory) kprintf("rmdir: not a directory: %s\n", argv[i]);
        else if (!vfs_remove(path)) kprintf("rmdir: could not remove %s (not empty?)\n", argv[i]);
    }
}

/* ---- Copying and moving -------------------------------------------------- */

/* Copy one file's bytes into `to`, making or emptying it first. */
static bool copy_file(const struct vfs_node *source, const char *to) {
    struct vfs_node target;
    if (vfs_find(to, &target)) {
        if (target.is_directory || !vfs_truncate(&target)) return false;
    } else if (!vfs_create(to, false, &target)) {
        return false;
    }
    uint8_t *buffer = kmalloc(4096);
    if (buffer == NULL) return false;
    bool ok = true;
    for (uint64_t offset = 0; offset < source->size; ) {
        int64_t n = vfs_read(source, offset, buffer, 4096);
        if (n <= 0 || vfs_write(&target, offset, buffer, n) != n) {
            ok = false;
            break;
        }
        offset += n;
    }
    kfree(buffer);
    return ok;
}

/* Copy a file, or with `recursive` a whole directory, from `from` to `to`. */
static bool copy_path(const char *from, const char *to, bool recursive) {
    struct vfs_node source;
    if (!vfs_find(from, &source)) return false;
    if (!source.is_directory) return copy_file(&source, to);
    if (!recursive) {
        kprintf("cp: %s is a directory (use cp -r)\n", from);
        return true;
    }
    struct vfs_node made;
    if (!vfs_find(to, &made) && !vfs_create(to, true, &made)) return false;
    struct listing l;
    gather(from, &l);
    bool ok = true;
    for (int i = 0; i < l.count; i++) {
        char child_from[PATH_MAX], child_to[PATH_MAX];
        if (!path_resolve(from, l.entries[i].name, child_from) ||
            !path_resolve(to, l.entries[i].name, child_to) ||
            !copy_path(child_from, child_to, true)) ok = false;
    }
    kfree(l.entries);
    return ok;
}

/* Where SOURCE goes for "cp SOURCE DEST" and "mv SOURCE DEST": into DEST
   if DEST is a directory, otherwise DEST itself. */
static bool destination(const char *source, const char *dest, char *out) {
    struct vfs_node node;
    if (vfs_find(dest, &node) && node.is_directory) return path_resolve(dest, base_name(source), out);
    memcpy(out, dest, strlen(dest) + 1);
    return true;
}

static void cmd_cp(int argc, char **argv) {
    bool recursive = argc > 1 && strcmp(argv[1], "-r") == 0;
    int first = recursive ? 2 : 1;
    if (argc - first < 2) {
        shell_usage(argv[0]);
        return;
    }
    char dest[PATH_MAX];
    if (!shell_path(argv[argc - 1], dest)) return;
    for (int i = first; i < argc - 1; i++) {      /* every word but the last is a source */
        char from[PATH_MAX], to[PATH_MAX];
        if (!shell_path(argv[i], from) || !destination(from, dest, to)) continue;
        size_t n = strlen(from);
        if (strcmp(from, to) == 0) {
            kprintf("cp: %s and its copy would be the same file\n", argv[i]);
        } else if (strncmp(to, from, n) == 0 && to[n] == '/') {
            /* "cp -r a a/b" would copy b into itself, again and again. */
            kprintf("cp: cannot copy %s into itself\n", argv[i]);
        } else if (!copy_path(from, to, recursive)) {
            kprintf("cp: could not copy %s\n", argv[i]);
        }
    }
}

static void cmd_mv(int argc, char **argv) {
    bool verbose = false;
    int last = argc - 1;
    if (last > 0 && strcmp(argv[last], "-v") == 0) {   /* mv A B -v */
        verbose = true;
        last--;
    }
    int first = 1;
    if (first < last && strcmp(argv[first], "-v") == 0) {   /* mv -v A B */
        verbose = true;
        first++;
    }
    if (last - first < 1) {
        shell_usage(argv[0]);
        return;
    }
    char dest[PATH_MAX];
    if (!shell_path(argv[last], dest)) return;
    for (int i = first; i < last; i++) {
        char from[PATH_MAX], to[PATH_MAX];
        if (!shell_path(argv[i], from) || !destination(from, dest, to)) continue;
        /* Moving onto an existing file replaces it, as on Unix. */
        struct vfs_node source, target;
        if (vfs_find(from, &source) && vfs_find(to, &target) && !source.is_directory &&
            !target.is_directory && strcmp(from, to) != 0) {
            vfs_remove(to);
        }
        if (!vfs_rename(from, to)) {
            kprintf("mv: could not move %s to %s (missing, or on another file system?)\n",
                    argv[i], argv[last]);
        } else if (verbose) {
            kprintf("renamed '%s' -> '%s'\n", from, to);
        }
    }
}

/* ---- find ---------------------------------------------------------------- */

struct find_options {
    const char *name;                            /* -name PATTERN, or NULL      */
    bool empty;                                  /* -empty                      */
    bool remove;                                 /* -delete: remove, not print  */
};

static void find_in(const char *path, const char *shown, const struct find_options *o,
                    int depth) {
    struct vfs_node node;
    if (depth > 16 || !vfs_find(path, &node)) return;
    struct listing l = { NULL, 0, 0, true };
    if (node.is_directory) gather(path, &l);

    bool fits = true;
    if (o->name && !wildcard_match(o->name, base_name(shown))) fits = false;
    if (o->empty && (node.is_directory ? l.count != 0 : node.size != 0)) fits = false;
    if (fits && !o->remove) kprintf("%s\n", shown);

    for (int i = 0; i < l.count; i++) {
        char child[PATH_MAX], child_shown[PATH_MAX];
        size_t n = strlen(shown);
        if (n + strlen(l.entries[i].name) + 2 > PATH_MAX ||
            !path_resolve(path, l.entries[i].name, child)) continue;
        memcpy(child_shown, shown, n);
        size_t m = n;
        if (n == 0 || shown[n - 1] != '/') child_shown[m++] = '/';
        memcpy(child_shown + m, l.entries[i].name, strlen(l.entries[i].name) + 1);
        find_in(child, child_shown, o, depth + 1);
    }
    kfree(l.entries);
    /* Delete last, after everything inside: a directory whose contents all
       fitted is empty by now. Never the directory the search started in. */
    if (fits && o->remove && depth > 0 && !vfs_remove(path)) {
        kprintf("find: could not delete %s\n", shown);
    }
}

static void cmd_find(int argc, char **argv) {
    struct find_options o = { NULL, false, false };
    const char *start = ".";
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-name") == 0 && i + 1 < argc) {
            o.name = argv[++i];
        } else if (strcmp(argv[i], "-empty") == 0) {
            o.empty = true;
        } else if (strcmp(argv[i], "-delete") == 0) {
            o.remove = true;
        } else if (argv[i][0] != '-') {
            start = argv[i];
        } else {
            shell_usage(argv[0]);
            return;
        }
    }
    char path[PATH_MAX];
    if (shell_path(start, path)) find_in(path, start, &o, 0);
}

const struct command file_commands[] = {
    { "pwd",    "pwd",               "show the working directory",               NEEDS_FILES, cmd_pwd },
    { "cd",     "cd [DIR | ~ | .. | -]", "change the working directory",        NEEDS_FILES, cmd_cd },
    { "mounts", "mounts",            "list the mounted file systems",            NEEDS_FILES, cmd_mounts },
    { "ls",     "ls [-alr] [PATH]",  "list a directory (-a hidden, -l long, -r reverse)", NEEDS_FILES, cmd_ls },
    { "save",   "save FILE TEXT",    "make FILE hold one line, TEXT",            NEEDS_FILES, cmd_save },
    { "append", "append FILE TEXT",  "add a line of TEXT to the end of FILE",    NEEDS_FILES, cmd_append },
    { "touch",  "touch FILE...",     "make empty files, or update their time",   NEEDS_FILES, cmd_touch },
    { "mkdir",  "mkdir DIR...",      "make directories",                         NEEDS_FILES, cmd_mkdir },
    { "rm",     "rm [-rif] PATH...", "remove files (-r directories too, -i ask, -f quiet)", NEEDS_FILES, cmd_rm },
    { "rmdir",  "rmdir DIR...",      "remove empty directories",                 NEEDS_FILES, cmd_rmdir },
    { "cp",     "cp [-r] FROM... TO", "copy files (-r directories too)",         NEEDS_FILES, cmd_cp },
    { "mv",     "mv [-v] FROM... TO", "move or rename files and directories",    NEEDS_FILES, cmd_mv },
    { "find",   "find [DIR] [-name PATTERN] [-empty] [-delete]", "search for files below DIR", NEEDS_FILES, cmd_find },
    { NULL, NULL, NULL, NEEDS_FILES, NULL },
};
