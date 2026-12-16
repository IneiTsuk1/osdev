#pragma once
#include <stdbool.h>

/* Read commands from the keyboard and run them. Never returns.
   `have_disk` says whether the disk commands can be used. */
void shell_run(bool have_disk);
