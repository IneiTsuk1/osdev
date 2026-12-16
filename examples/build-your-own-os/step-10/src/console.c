#include <stdint.h>
#include <stdbool.h>
#include "console.h"
#include "string.h"
#include "font8x8_basic.h"

/* Each character in the font is 8 x 8 pixels. We draw every font pixel
   as a SCALE x SCALE square, so characters are big enough to read. */
#define SCALE   2
#define CHAR_W  (8 * SCALE)
#define CHAR_H  (8 * SCALE)

#define FOREGROUND 0x00E5E7EB   /* light grey */
#define BACKGROUND 0x001E3A8A   /* dark blue  */

static struct limine_framebuffer *screen;
static uint64_t columns, rows;      /* how many characters fit         */
static uint64_t cursor_x, cursor_y; /* where the next character goes   */
static bool ready = false;

/* Address of the first pixel of row y. */
static uint32_t *pixel_row(uint64_t y) {
    return (uint32_t *)((uint8_t *)screen->address + y * screen->pitch);
}

static void fill_rect(uint64_t x, uint64_t y, uint64_t w, uint64_t h, uint32_t colour) {
    for (uint64_t row = y; row < y + h; row++) {
        uint32_t *line = pixel_row(row);
        for (uint64_t col = x; col < x + w; col++) line[col] = colour;
    }
}

/* Draw character c in the text cell at (cx, cy). */
static void draw_char(char c, uint64_t cx, uint64_t cy) {
    const uint8_t *glyph = (const uint8_t *)font8x8_basic[(uint8_t)c & 0x7F];
    for (int gy = 0; gy < 8; gy++) {
        for (int gx = 0; gx < 8; gx++) {
            /* Bit 0 of each byte is the leftmost pixel of that row. */
            bool on = (glyph[gy] >> gx) & 1;
            fill_rect(cx * CHAR_W + gx * SCALE, cy * CHAR_H + gy * SCALE,
                      SCALE, SCALE, on ? FOREGROUND : BACKGROUND);
        }
    }
}

/* Move every line of text up by one and clear the bottom line. */
static void scroll(void) {
    uint64_t line_bytes = CHAR_H * screen->pitch;
    memmove(pixel_row(0), pixel_row(CHAR_H), (rows - 1) * line_bytes);
    fill_rect(0, (rows - 1) * CHAR_H, columns * CHAR_W, CHAR_H, BACKGROUND);
}

static void new_line(void) {
    cursor_x = 0;
    if (cursor_y + 1 < rows) {
        cursor_y++;
    } else {
        scroll();
    }
}

void console_clear(void) {
    fill_rect(0, 0, screen->width, screen->height, BACKGROUND);
    cursor_x = cursor_y = 0;
}

void console_init(struct limine_framebuffer *fb) {
    /* We only know how to draw 32-bit pixels. */
    if (fb->bpp != 32) return;
    screen = fb;
    columns = fb->width / CHAR_W;
    rows = fb->height / CHAR_H;
    ready = true;
    console_clear();
}

void console_putc(char c) {
    if (!ready) return;
    switch (c) {
    case '\n':
        new_line();
        return;
    case '\r':
        cursor_x = 0;
        return;
    case '\b':                       /* move back one character */
        if (cursor_x > 0) cursor_x--;
        return;
    case '\t':
        do console_putc(' '); while (cursor_x % 4 != 0);
        return;
    }
    draw_char(c, cursor_x, cursor_y);
    if (++cursor_x == columns) new_line();
}
