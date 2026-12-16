#pragma once
#include <stdbool.h>
#include <stddef.h>

/* What a command needs before it can run. */
enum needs { NEEDS_NOTHING, NEEDS_DISK, NEEDS_FILES };

/* One shell command. argv[0] is the command's own name. */
struct command {
    const char *name;
    const char *usage;              /* how to type it, for help and errors */
    const char *about;              /* what it does, in one line           */
    enum needs needs;
    void (*run)(int argc, char **argv);
};

/* The command tables, each ending with an entry whose name is NULL. */
extern const struct command system_commands[];   /* cmd_system.c */
extern const struct command file_commands[];     /* cmd_files.c  */
extern const struct command text_commands[];     /* cmd_text.c   */

#define MAX_ARGS 16

/* The working directory: where paths that do not start with '/' begin. */
const char *shell_cwd(void);
void shell_set_cwd(const char *path);

/* Turn a path typed by the user into a full path (PATH_MAX bytes), using
   the working directory. Prints an error and returns false if too long. */
bool shell_path(const char *input, char *out);

/* Print "Usage: ..." for the command called `name`. */
void shell_usage(const char *name);

/* Join argv[from] to argv[argc - 1] with spaces, into `out` (`size` bytes). */
void shell_join(int argc, char **argv, int from, char *out, size_t size);

/* Read commands from the keyboard and run them. Never returns.
   `have_disk` and `have_files` say whether the disk and file commands can be used. */
void shell_run(bool have_disk, bool have_files);
