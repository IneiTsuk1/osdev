#include <stdint.h>
#include "shell.h"
#include "line.h"
#include "console.h"
#include "print.h"
#include "string.h"
#include "vfs.h"
#include "path.h"

static bool disk_ready;
static bool files_ready;
static char cwd[PATH_MAX] = "/";

const char *shell_cwd(void) {
    return cwd;
}

void shell_set_cwd(const char *path) {
    memcpy(cwd, path, strlen(path) + 1);         /* already a full path */
}

bool shell_path(const char *input, char *out) {
    if (path_resolve(cwd, input, out)) return true;
    kprintf("Path too long: %s\n", input);
    return false;
}

/* ---- The commands the shell itself provides ----------------------------- */

static void cmd_help(int argc, char **argv);
static void cmd_history(int argc, char **argv);

static void cmd_clear(int argc, char **argv) {
    (void)argc; (void)argv;
    console_clear();
}

static const struct command shell_commands[] = {
    { "help",    "help [COMMAND]", "list the commands, or explain one", NEEDS_NOTHING, cmd_help },
    { "history", "history",        "list the commands you typed, numbered for !N", NEEDS_NOTHING, cmd_history },
    { "clear",   "clear",          "clear the screen (or press Ctrl+L)", NEEDS_NOTHING, cmd_clear },
    { NULL, NULL, NULL, NEEDS_NOTHING, NULL },
};

/* Every table of commands, searched in this order. */
static const struct command *const tables[] = {
    shell_commands, system_commands, file_commands, text_commands,
};
#define TABLE_COUNT (sizeof(tables) / sizeof(tables[0]))

static const struct command *find_command(const char *name) {
    for (size_t t = 0; t < TABLE_COUNT; t++) {
        for (const struct command *c = tables[t]; c->name; c++) {
            if (strcmp(c->name, name) == 0) return c;
        }
    }
    return NULL;
}

static void cmd_help(int argc, char **argv) {
    if (argc > 1) {
        const struct command *c = find_command(argv[1]);
        if (c == NULL) kprintf("help: no command called %s\n", argv[1]);
        else kprintf("%s\n  %s\n", c->usage, c->about);
        return;
    }
    for (size_t t = 0; t < TABLE_COUNT; t++) {
        for (const struct command *c = tables[t]; c->name; c++) {
            kprintf("  %s", c->usage);
            for (size_t i = strlen(c->usage); i < 22; i++) kprintf(" ");   /* line up */
            kprintf("%s\n", c->about);
        }
    }
    kprintf("Keys: Up/Down history, Tab completes, Ctrl+R searches, Ctrl+C cancels.\n");
}

static void cmd_history(int argc, char **argv) {
    (void)argc; (void)argv;
    for (int n = line_history_first(); n <= line_history_last(); n++) {
        kprintf("%5d  %s\n", n, line_history_get(n));
    }
}

void shell_usage(const char *name) {
    const struct command *c = find_command(name);
    if (c) kprintf("Usage: %s\n", c->usage);
}

void shell_join(int argc, char **argv, int from, char *out, size_t size) {
    size_t used = 0;
    for (int i = from; i < argc; i++) {
        for (const char *p = argv[i]; *p && used + 1 < size; p++) out[used++] = *p;
        if (i + 1 < argc && used + 1 < size) out[used++] = ' ';
    }
    out[used] = '\0';
}

/* ---- Tab completion ----------------------------------------------------- */

static line_add_fn adding;          /* where completions go */
static char completion_dir[LINE_MAX];   /* the "docs/" part of "docs/A-L" */

static bool add_file(const struct vfs_node *entry, void *context) {
    (void)context;
    char candidate[MATCH_MAX];
    size_t dir_length = strlen(completion_dir);
    size_t name_length = strlen(entry->name);
    if (dir_length + name_length + 2 > sizeof(candidate)) return true;
    memcpy(candidate, completion_dir, dir_length);
    memcpy(candidate + dir_length, entry->name, name_length);
    size_t n = dir_length + name_length;
    if (entry->is_directory) candidate[n++] = '/';
    candidate[n] = '\0';
    adding(candidate);
    return true;
}

static void complete(const char *word, size_t length, int word_number, line_add_fn add) {
    if (word_number == 0) {                      /* the first word: a command */
        for (size_t t = 0; t < TABLE_COUNT; t++) {
            for (const struct command *c = tables[t]; c->name; c++) add(c->name);
        }
        return;
    }
    if (!files_ready) return;
    /* Any later word: a path. List the directory part, offer the names in it. */
    size_t slash = length;
    while (slash > 0 && word[slash - 1] != '/') slash--;
    memcpy(completion_dir, word, slash);
    completion_dir[slash] = '\0';
    adding = add;
    char dir[PATH_MAX];                          /* relative to the working directory */
    if (path_resolve(cwd, slash ? completion_dir : ".", dir)) vfs_list(dir, add_file, NULL);
}

/* ---- Running a line ----------------------------------------------------- */

/* Split `line` into words at spaces, in place. Returns how many. */
static int split_words(char *line, char **argv) {
    int argc = 0;
    char *p = line;
    while (*p) {
        while (*p == ' ') *p++ = '\0';
        if (*p == '\0') break;
        if (argc == MAX_ARGS) {
            kprintf("Too many words: at most %d\n", MAX_ARGS);
            return 0;
        }
        argv[argc++] = p;
        while (*p && *p != ' ') p++;
    }
    return argc;
}

/* "!!" is the last command, "!N" is command number N from `history`.
   Returns false if there is no such command. */
static bool expand_history(char *line) {
    if (line[0] != '!') return true;
    const char *found;
    if (strcmp(line, "!!") == 0) {
        found = line_history_get(line_history_last());
    } else {
        int n = 0;
        for (const char *p = line + 1; *p >= '0' && *p <= '9'; p++) n = n * 10 + (*p - '0');
        found = line_history_get(n);
    }
    if (found == NULL) {
        kprintf("%s: no such command in the history\n", line);
        return false;
    }
    memcpy(line, found, strlen(found) + 1);
    kprintf("%s\n", line);                       /* show what is being run */
    return true;
}

static void run_line(char *line) {
    char *argv[MAX_ARGS];
    int argc = split_words(line, argv);
    if (argc == 0) return;
    const struct command *c = find_command(argv[0]);
    if (c == NULL) {
        kprintf("Unknown command: %s (type help)\n", argv[0]);
    } else if (c->needs == NEEDS_DISK && !disk_ready) {
        kprintf("No disk.\n");
    } else if (c->needs == NEEDS_FILES && !files_ready) {
        kprintf("No file system.\n");
    } else {
        c->run(argc, argv);
    }
}

void shell_run(bool have_disk, bool have_files) {
    char line[LINE_MAX];
    char copy[LINE_MAX];
    char prompt[PATH_MAX + 8];
    disk_ready = have_disk;
    files_ready = have_files;
    struct vfs_node home;                        /* start at home, if there is one */
    if (files_ready && vfs_find(HOME_DIR, &home) && home.is_directory) shell_set_cwd(HOME_DIR);
    kprintf("\nType help and press Enter.\n");
    for (;;) {
        /* The prompt shows where you are, such as "root:/home> ". */
        size_t n = strlen(cwd);
        memcpy(prompt, "root:", 5);
        memcpy(prompt + 5, cwd, n);
        memcpy(prompt + 5 + n, "> ", 3);
        enum line_result result = line_read(prompt, line, complete);
        if (result == LINE_END) {
            kprintf("(Ctrl+D ends a session, but this shell is all there is. Type reboot to restart.)\n");
            continue;
        }
        size_t length = strlen(line);            /* Tab can leave a space at the end */
        while (length > 0 && line[length - 1] == ' ') line[--length] = '\0';
        if (result == LINE_CANCELLED || !expand_history(line)) continue;
        line_history_add(line);
        memcpy(copy, line, sizeof(copy));        /* split_words changes its line */
        run_line(copy);
    }
}
