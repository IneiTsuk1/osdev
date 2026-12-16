#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "limine.h"

void console_init(struct limine_framebuffer *fb);
void console_putc(char c);
void console_clear(void);

/* How many characters fit on one line, and how many lines on the screen. */
uint64_t console_columns(void);
uint64_t console_rows(void);

/* Show or hide a block cursor where the next character will go. */
void console_show_cursor(bool show);
