#include "gfx.h"
#include "shell.h"
#include "keyboard.h"
#include "print.h"
#include "random.h"
#include "string.h"
#include "thread.h"
#include "timer.h"

#define BACKGROUND RGB(16, 24, 48)

/* Wait until a key is pressed, without taking it from anyone but us. */
static void wait_for_key(void) {
    while (keyboard_poll() < 0) thread_sleep(20);
}

/* gfx: draw a still picture of what gfx.c can do, until a key is pressed. */
static void picture(struct canvas *c) {
    gfx_fill(c, 0, 0, c->width, c->height, BACKGROUND);
    gfx_text(c, 40, 30, "Drawing with a back buffer", RGB(255, 255, 255), 3);
    gfx_text(c, 40, 70, "Press any key to go back to the shell", RGB(150, 160, 190), 2);

    /* A fan of lines, from one corner of a square. */
    for (int i = 0; i <= 16; i++) {
        gfx_line(c, 60, 440, 60 + i * 20, 120, RGB(80 + i * 10, 200, 255 - i * 10));
        gfx_line(c, 60, 440, 380, 120 + i * 20, RGB(255 - i * 10, 120 + i * 8, 90));
    }

    /* Filled and outlined rectangles and circles. */
    gfx_fill(c, 440, 130, 200, 120, RGB(220, 60, 60));
    gfx_fill(c, 500, 180, 200, 120, RGB(60, 200, 120));
    gfx_fill(c, 560, 230, 200, 120, RGB(60, 120, 230));
    for (int r = 20; r <= 140; r += 20) gfx_circle(c, 960, 300, r, RGB(255, 200, 60), false);
    gfx_circle(c, 960, 300, 12, RGB(255, 255, 255), true);

    /* Text at three sizes. Only the letters are drawn: the stripes show through. */
    for (int i = 0; i < 6; i++) gfx_fill(c, 40, 500 + i * 40, 1200, 20, RGB(40, 50, 90));
    gfx_text(c, 60, 510, "Small text, scale 1", RGB(255, 255, 255), 1);
    gfx_text(c, 60, 560, "Bigger text, scale 2", RGB(255, 255, 255), 2);
    gfx_text(c, 60, 620, "Big text, scale 4", RGB(255, 220, 120), 4);
    gfx_present_all();
}

/* gfx balls [N] [dirty]: bounce N balls for 5 seconds as fast as we can.
   Each frame erases the balls, moves them and draws them again in the back
   buffer, then copies it to the screen: all of it, or with "dirty" only
   the rectangles that changed. */
#define MAX_BALLS 64
#define RADIUS 20

struct ball { int x, y, dx, dy; uint32_t colour; };

static void bounce(struct canvas *c, int count, bool dirty, uint64_t *frames, uint64_t *ticks) {
    struct ball balls[MAX_BALLS];
    for (int i = 0; i < count; i++) {
        uint64_t r = random_u64();
        balls[i].x = RADIUS + (int)(r % (uint64_t)(c->width - 2 * RADIUS));
        balls[i].y = 100 + RADIUS + (int)((r >> 16) % (uint64_t)(c->height - 100 - 2 * RADIUS));
        balls[i].dx = (int)((r >> 32) % 4) + 1;               /* 1 to 4 pixels a frame */
        balls[i].dy = (int)((r >> 40) % 4) + 1;
        if (r & (1ull << 62)) balls[i].dx = -balls[i].dx;
        if (r & (1ull << 63)) balls[i].dy = -balls[i].dy;
        balls[i].colour = RGB(80 + (r >> 48) % 176, 80 + (r >> 56) % 176, 200);
    }
    gfx_fill(c, 0, 0, c->width, c->height, BACKGROUND);
    gfx_text(c, 20, 20, dirty ? "Copying only what changed" : "Copying the whole screen",
             RGB(255, 255, 255), 2);
    gfx_present_all();

    uint64_t start = timer_ticks(), n = 0;
    while (timer_ticks() - start < 500 && keyboard_poll() < 0) {      /* 5 seconds */
        for (int i = 0; i < count; i++) {
            struct ball *b = &balls[i];
            int old_x = b->x, old_y = b->y;
            gfx_fill(c, old_x - RADIUS, old_y - RADIUS, 2 * RADIUS + 1, 2 * RADIUS + 1, BACKGROUND);
            b->x += b->dx;
            b->y += b->dy;
            if (b->x < RADIUS || b->x >= c->width - RADIUS) b->dx = -b->dx;
            if (b->y < 100 + RADIUS || b->y >= c->height - RADIUS) b->dy = -b->dy;
            gfx_circle(c, b->x, b->y, RADIUS, b->colour, true);
            if (dirty) {
                /* The old place and the new one, as one rectangle: a
                   ball moves at most 4 pixels, so they overlap. */
                int left = (old_x < b->x ? old_x : b->x) - RADIUS;
                int top = (old_y < b->y ? old_y : b->y) - RADIUS;
                int dx = b->dx < 0 ? -b->dx : b->dx, dy = b->dy < 0 ? -b->dy : b->dy;
                gfx_present(left, top, 2 * RADIUS + 1 + dx, 2 * RADIUS + 1 + dy);
            }
        }
        if (!dirty) gfx_present_all();
        n++;
    }
    *frames = n;
    *ticks = timer_ticks() - start;
}

static void cmd_gfx(int argc, char **argv) {
    int count = 0;
    bool dirty = false;
    if (argc >= 2) {
        if (strcmp(argv[1], "balls") != 0) {
            shell_usage(argv[0]);
            return;
        }
        count = 10;
        for (int i = 2; i < argc; i++) {
            if (strcmp(argv[i], "dirty") == 0) {
                dirty = true;
            } else if (argv[i][0] >= '1' && argv[i][0] <= '9') {
                count = 0;
                for (const char *p = argv[i]; *p >= '0' && *p <= '9'; p++) count = count * 10 + (*p - '0');
                if (count > MAX_BALLS) count = MAX_BALLS;
            } else {
                shell_usage(argv[0]);
                return;
            }
        }
    }

    struct canvas *c = gfx_begin();
    if (c == NULL) {
        shell_error("gfx: no screen, or it is in use, or no memory for a back buffer\n");
        return;
    }
    if (count == 0) {
        picture(c);
        wait_for_key();
        gfx_end();
        return;
    }
    uint64_t frames, ticks;
    bounce(c, count, dirty, &frames, &ticks);
    gfx_end();
    if (ticks == 0) ticks = 1;
    kprintf("%lu frames in %lu.%02lu s: %lu frames a second, copying %s\n", frames,
            ticks / 100, ticks % 100, frames * 100 / ticks,
            dirty ? "only what changed" : "the whole screen each frame");
}

const struct command gfx_commands[] = {
    { "gfx", "gfx [balls [N] [dirty]]", "draw shapes, or bounce N balls and count frames", NEEDS_NOTHING, cmd_gfx },
    { NULL, NULL, NULL, NEEDS_NOTHING, NULL },
};
