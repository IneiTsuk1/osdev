#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "limine.h"
#include "print.h"
#include "serial.h"

/* ---- Requests to the bootloader ---------------------------------------- */

/* Which version of the Limine protocol we speak. */
__attribute__((used, section(".limine_requests")))
static volatile uint64_t limine_base_revision[] = LIMINE_BASE_REVISION(6);

/* Ask Limine for a framebuffer: memory we can draw pixels into. */
__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID,
    .revision = 0,
};

/* Markers so Limine can find all our requests quickly. */
__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t limine_requests_start_marker[] = LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t limine_requests_end_marker[] = LIMINE_REQUESTS_END_MARKER;

/* ---- Helpers ------------------------------------------------------------ */

/* Stop the CPU forever. "hlt" sleeps until an interrupt; the loop sends it
   back to sleep if one ever arrives. */
static void halt(void) {
    for (;;) {
        __asm__ volatile ("hlt");
    }
}

/* ---- Entry point -------------------------------------------------------- */

void kmain(void) {
    if (!LIMINE_BASE_REVISION_SUPPORTED(limine_base_revision)) {
        halt();
    }

    serial_init();
    kprintf("Hello from my kernel!\n");
    kprintf("kmain is at %p\n", (void *)kmain);

    if (framebuffer_request.response == NULL ||
        framebuffer_request.response->framebuffer_count < 1) {
        halt();
    }

    struct limine_framebuffer *fb = framebuffer_request.response->framebuffers[0];
    kprintf("Screen: %lu x %lu pixels, %u bits per pixel\n",
            fb->width, fb->height, (unsigned)fb->bpp);
    kprintf("Numbers: %d, %u, 0x%x, padded: %05d\n", -42, 42u, 0xBEEF, 7);

    /* Paint every pixel dark blue. Each pixel is 4 bytes, and each row
       is fb->pitch bytes long. */
    for (uint64_t y = 0; y < fb->height; y++) {
        uint32_t *row = (uint32_t *)((uint8_t *)fb->address + y * fb->pitch);
        for (uint64_t x = 0; x < fb->width; x++) {
            row[x] = 0x001E3A8A;
        }
    }

    halt();
}
