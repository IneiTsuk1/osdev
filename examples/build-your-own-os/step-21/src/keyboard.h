#pragma once

/* Start handling key presses from the PS/2 keyboard (IRQ 1). */
void keyboard_init(void);

/* Wait for the next typed character and return it. */
char keyboard_getchar(void);
