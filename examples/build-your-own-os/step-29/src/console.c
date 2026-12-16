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
static bool cursor_wanted;          /* console_show_cursor(true) was called */
static bool cursor_drawn;           /* the cursor's cell is inverted now    */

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

/* Draw character c in the text cell at (cx, cy), in the given colours. */
static void draw_char_in(char c, uint64_t cx, uint64_t cy, uint32_t fg, uint32_t bg) {
    const uint8_t *glyph = (const uint8_t *)font8x8_basic[(uint8_t)c & 0x7F];
    for (int gy = 0; gy < 8; gy++) {
        for (int gx = 0; gx < 8; gx++) {
            /* Bit 0 of each byte is the leftmost pixel of that row. */
            bool on = (glyph[gy] >> gx) & 1;
            fill_rect(cx * CHAR_W + gx * SCALE, cy * CHAR_H + gy * SCALE,
                      SCALE, SCALE, on ? fg : bg);
        }
    }
}

static void draw_char(char c, uint64_t cx, uint64_t cy) {
    draw_char_in(c, cx, cy, FOREGROUND, BACKGROUND);
}

/* Swap the two colours in the cell at (cx, cy). Doing it twice puts the
   cell back exactly, so the cursor never needs to know which character
   is under it. */
static void invert_cell(uint64_t cx, uint64_t cy) {
    for (uint64_t y = cy * CHAR_H; y < (cy + 1) * CHAR_H; y++) {
        uint32_t *line = pixel_row(y);
        for (uint64_t x = cx * CHAR_W; x < (cx + 1) * CHAR_W; x++) {
            line[x] = line[x] == FOREGROUND ? BACKGROUND : FOREGROUND;
        }
    }
}

static void hide_cursor(void) {
    if (cursor_drawn) invert_cell(cursor_x, cursor_y);
    cursor_drawn = false;
}

static void draw_cursor(void) {
    if (cursor_wanted && !cursor_drawn) {
        invert_cell(cursor_x, cursor_y);
        cursor_drawn = true;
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
    if (!ready) return;
    fill_rect(0, 0, screen->width, screen->height, BACKGROUND);
    cursor_x = cursor_y = 0;
    cursor_drawn = false;
    draw_cursor();
}

uint64_t console_columns(void) {
    return ready ? columns : 80;
}

uint64_t console_rows(void) {
    return ready ? rows : 25;
}

void console_show_cursor(bool show) {
    if (!ready) return;
    cursor_wanted = show;
    if (show) draw_cursor();
    else hide_cursor();
}

void console_draw_at(uint64_t column, uint64_t row, char c, bool inverted) {
    if (!ready || column >= columns || row >= rows) return;
    bool on_cursor = cursor_drawn && column == cursor_x && row == cursor_y;
    if (on_cursor) hide_cursor();
    draw_char_in(c, column, row, inverted ? BACKGROUND : FOREGROUND,
                 inverted ? FOREGROUND : BACKGROUND);
    if (on_cursor) draw_cursor();
}

void console_move_cursor(uint64_t column, uint64_t row) {
    if (!ready || column >= columns || row >= rows) return;
    hide_cursor();
    cursor_x = column;
    cursor_y = row;
    draw_cursor();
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

static void put(char c) {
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
        do put(' '); while (cursor_x % 4 != 0);
        return;
    }
    draw_char(c, cursor_x, cursor_y);
    if (++cursor_x == columns) new_line();
}

void console_putc(char c) {
    if (!ready) return;
    hide_cursor();                   /* never draw over (or scroll) the cursor */
    put(c);
    draw_cursor();
}
