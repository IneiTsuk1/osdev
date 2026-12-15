#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "keyboard.h"
#include "io.h"
#include "irq.h"
#include "thread.h"
#include "lock.h"

#define KEYBOARD_DATA 0x60

/* Scan code set 1, as sent by the PC keyboard controller: the character for
   each key, without and with Shift (US layout). 0 means "no character". */
static const char normal_map[58] = {
    0,   27,  '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0,   'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
    0,   '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,
    '*', 0,   ' ',
};
static const char shift_map[58] = {
    0,   27,  '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
    '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
    0,   'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
    0,   '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,
    '*', 0,   ' ',
};

#define LEFT_SHIFT  0x2A
#define RIGHT_SHIFT 0x36
#define CAPS_LOCK   0x3A
#define RELEASED    0x80   /* bit 7 set: the key was let go */
#define EXTENDED    0xE0   /* prefix for extra keys such as the arrows */

static bool shift_held, caps_lock, extended;

/* A ring buffer: the interrupt handler adds characters at `head`,
   keyboard_getchar takes them from `tail`. */
#define BUFFER_SIZE 128
static char buffer[BUFFER_SIZE];
static volatile uint32_t head, tail;
static struct thread *waiting;     /* a thread blocked in keyboard_getchar */

static void buffer_put(char c) {
    uint32_t next = (head + 1) % BUFFER_SIZE;
    if (next == tail) return;          /* full: drop the key rather than overwrite */
    buffer[head] = c;
    head = next;
}

static void keyboard_irq(void) {
    uint8_t code = inb(KEYBOARD_DATA);

    if (code == EXTENDED) { extended = true; return; }
    if (extended) { extended = false; return; }   /* ignore arrows etc. for now */

    bool released = code & RELEASED;
    uint8_t key = code & ~RELEASED;

    if (key == LEFT_SHIFT || key == RIGHT_SHIFT) { shift_held = !released; return; }
    if (released) return;
    if (key == CAPS_LOCK) { caps_lock = !caps_lock; return; }
    if (key >= sizeof(normal_map)) return;

    char c = shift_held ? shift_map[key] : normal_map[key];
    /* Caps Lock flips the case of letters only. */
    if (caps_lock && c >= 'a' && c <= 'z') c -= 32;
    else if (caps_lock && c >= 'A' && c <= 'Z') c += 32;
    if (c) {
        buffer_put(c);
        if (waiting) {              /* someone is waiting for a key: wake them */
            thread_unblock(waiting);
            waiting = NULL;
        }
    }
}

void keyboard_init(void) {
    while (inb(0x64) & 1) inb(KEYBOARD_DATA);   /* throw away any old bytes */
    irq_register(1, keyboard_irq);              /* IRQ 1 is the keyboard */
}

char keyboard_getchar(void) {
    /* Interrupts off, so a key cannot arrive between checking the buffer
       and blocking: it would wake nobody and we would wait forever. */
    uint64_t flags = interrupts_off();
    while (head == tail) {
        waiting = thread_current();
        thread_block();             /* the keyboard interrupt will wake us */
    }
    char c = buffer[tail];
    tail = (tail + 1) % BUFFER_SIZE;
    interrupts_restore(flags);
    return c;
}
