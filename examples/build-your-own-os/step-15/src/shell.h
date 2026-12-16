#pragma once
#include <stdbool.h>

/* Read commands from the keyboard and run them. Never returns.
   `have_disk` and `have_files` say whether the disk and file commands can be used. */
void shell_run(bool have_disk, bool have_files);
