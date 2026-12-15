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

#define MAX_ARGS 16

/* Print "Usage: ..." for the command called `name`. */
void shell_usage(const char *name);

/* Join argv[from] to argv[argc - 1] with spaces, into `out` (`size` bytes). */
void shell_join(int argc, char **argv, int from, char *out, size_t size);

/* Read commands from the keyboard and run them. Never returns.
   `have_disk` and `have_files` say whether the disk and file commands can be used. */
void shell_run(bool have_disk, bool have_files);
