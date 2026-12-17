#include "mouse.h"
#include "io.h"
#include "irq.h"
#include "lock.h"

/* The PS/2 controller (an "8042") has two ports: the keyboard, and an
   auxiliary port for the mouse. Both send their bytes through port 0x60;
   the status register says whose byte is waiting. */
#define PS2_DATA    0x60
#define PS2_STATUS  0x64            /* reading 0x64 gives the status ... */
#define PS2_COMMAND 0x64            /* ... writing it sends a command    */

#define STATUS_OUTPUT_FULL 0x01     /* a byte is waiting for us in 0x60  */
#define STATUS_INPUT_FULL  0x02     /* the controller has not taken our last byte yet */
#define STATUS_FROM_MOUSE  0x20     /* the waiting byte came from the mouse */

#define CMD_READ_CONFIG   0x20
#define CMD_WRITE_CONFIG  0x60
#define CMD_ENABLE_MOUSE  0xA8      /* switch the auxiliary port on      */
#define CMD_TO_MOUSE      0xD4      /* the next byte goes to the mouse   */

#define CONFIG_MOUSE_IRQ   0x02     /* raise IRQ 12 for mouse bytes      */
#define CONFIG_MOUSE_CLOCK 0x20     /* set: the mouse port's clock is off */

#define MOUSE_SET_DEFAULTS 0xF6
#define MOUSE_ENABLE       0xF4     /* start sending movement packets    */
#define MOUSE_ACK          0xFA

static int screen_width, screen_height;
static int x, y;
static uint8_t buttons;

/* Movements wait here until mouse_poll takes them. */
#define QUEUE_SIZE 64
static struct mouse_event queue[QUEUE_SIZE];
static uint32_t head, tail;
static struct lock mouse_lock;      /* the IRQ may run on another CPU than mouse_poll */

/* Wait (a little, not for ever) until we may write, or until a byte comes. */
static bool can_write(void) {
    for (int i = 0; i < 100000; i++) {
        if (!(inb(PS2_STATUS) & STATUS_INPUT_FULL)) return true;
    }
    return false;
}

static bool can_read(void) {
    for (int i = 0; i < 100000; i++) {
        if (inb(PS2_STATUS) & STATUS_OUTPUT_FULL) return true;
    }
    return false;
}

static void controller_command(uint8_t command) {
    can_write();
    outb(PS2_COMMAND, command);
}

/* Send one byte to the mouse and wait for its "got it" (0xFA). */
static bool mouse_command(uint8_t byte) {
    controller_command(CMD_TO_MOUSE);
    can_write();
    outb(PS2_DATA, byte);
    return can_read() && inb(PS2_DATA) == MOUSE_ACK;
}

/* A movement packet is 3 bytes:
     byte 0: bit 0 left, bit 1 right, bit 2 middle button, bit 3 always 1,
             bit 4 X is negative, bit 5 Y is negative, bits 6-7 overflow
     byte 1: X movement, the low 8 bits of a 9-bit number
     byte 2: Y movement, the same, with up as positive */
static uint8_t packet[3];
static int got;                     /* bytes of the packet so far */

static void mouse_irq(void) {
    uint8_t status = inb(PS2_STATUS);
    if (!(status & STATUS_OUTPUT_FULL) || !(status & STATUS_FROM_MOUSE)) return;
    uint8_t byte = inb(PS2_DATA);

    /* Bit 3 of the first byte is always set. If a byte was ever lost, the
       next "first" byte may really be a movement byte: wait for one with
       bit 3 set, to get back in step. */
    if (got == 0 && !(byte & 0x08)) return;
    packet[got++] = byte;
    if (got < 3) return;
    got = 0;
    if (packet[0] & 0xC0) return;   /* it moved too far to count: skip it */

    /* Put the sign bit in front of the 8 bits, making -256 .. 255. */
    int dx = packet[1] - ((packet[0] << 4) & 0x100);
    int dy = packet[2] - ((packet[0] << 3) & 0x100);

    lock_acquire(&mouse_lock);
    x += dx;
    y -= dy;                        /* the mouse says up; the screen counts down */
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= screen_width) x = screen_width - 1;
    if (y >= screen_height) y = screen_height - 1;
    buttons = packet[0] & 0x07;
    uint32_t next = (head + 1) % QUEUE_SIZE;
    if (next != tail) {             /* full: drop it, the next one has the position too */
        queue[head] = (struct mouse_event){ x, y, buttons };
        head = next;
    }
    lock_release(&mouse_lock);
}

bool mouse_init(int width, int height) {
    screen_width = width;
    screen_height = height;
    x = width / 2;
    y = height / 2;

    controller_command(CMD_ENABLE_MOUSE);
    controller_command(CMD_READ_CONFIG);
    if (!can_read()) return false;
    uint8_t config = inb(PS2_DATA);
    config &= ~(CONFIG_MOUSE_CLOCK | CONFIG_MOUSE_IRQ);     /* clock on, no IRQ yet */
    controller_command(CMD_WRITE_CONFIG);
    can_write();
    outb(PS2_DATA, config);

    /* Talk to the mouse with its IRQ off, so the answers wait for us in
       0x60 instead of going to mouse_irq. */
    if (!mouse_command(MOUSE_SET_DEFAULTS) || !mouse_command(MOUSE_ENABLE)) return false;

    while (inb(PS2_STATUS) & STATUS_OUTPUT_FULL) inb(PS2_DATA);   /* throw away leftovers */
    controller_command(CMD_WRITE_CONFIG);
    can_write();
    outb(PS2_DATA, config | CONFIG_MOUSE_IRQ);
    irq_register(12, mouse_irq);                    /* IRQ 12 is the mouse */
    return true;
}

void mouse_where(int *x_out, int *y_out) {
    lock_acquire(&mouse_lock);
    *x_out = x;
    *y_out = y;
    lock_release(&mouse_lock);
}

bool mouse_poll(struct mouse_event *e) {
    lock_acquire(&mouse_lock);
    bool have = head != tail;
    if (have) {
        *e = queue[tail];
        tail = (tail + 1) % QUEUE_SIZE;
    }
    lock_release(&mouse_lock);
    return have;
}
