#pragma once
#include <stdbool.h>
#include "gfx.h"

/* The desktop: a window manager and compositor (step 55). It runs in a
   thread of its own, owns the screen, and draws the windows on top of a
   wallpaper. The shell moves into a "Terminal" window. */

struct window;

/* Start the desktop. False if it runs already or the screen is taken. */
bool wm_start(void);

/* Ask the desktop to stop: it closes its windows and gives the screen
   back to the text console. */
void wm_stop(void);

bool wm_running(void);

/* Open a window whose drawing area (inside the frame) is width x height
   pixels, with its frame's top left corner at (x, y). NULL if the desktop
   is not running or there is no memory. The window starts all white. */
struct window *wm_open(const char *title, int x, int y, int width, int height);

/* The window's drawing area. Draw on it, then call wm_show. */
struct canvas *wm_canvas(struct window *w);

/* "I have drawn something new": the compositor shows it on its next frame. */
void wm_show(struct window *w);

/* Has someone clicked the window's close box? */
bool wm_close_requested(struct window *w);

/* Close the window. Never waits: the compositor takes it off the screen
   and frees it on its next frame. Do not use `w` afterwards. */
void wm_close(struct window *w);

/* Print the windows, from the bottom one to the top one. */
void wm_list(void);
