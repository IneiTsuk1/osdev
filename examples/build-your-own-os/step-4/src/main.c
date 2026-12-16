#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "limine.h"
#include "print.h"
#include "serial.h"
#include "console.h"
#include "gdt.h"
#include "idt.h"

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
    console_init(fb);

    kprintf("Welcome to My OS!\n\n");
    kprintf("Screen: %lu x %lu pixels\n", fb->width, fb->height);
    kprintf("Text:   %lu columns x %lu rows\n", fb->width / 16, fb->height / 16);

    gdt_init();
    uint16_t cs, tr;
    __asm__ volatile ("mov %%cs, %0" : "=r"(cs));
    __asm__ volatile ("str %0" : "=r"(tr));
    kprintf("GDT loaded: CS = 0x%02x, TSS = 0x%02x\n", cs, tr);

    idt_init();
    kprintf("IDT loaded.\n");

    /* Test 1: a breakpoint. The handler should print a message and return. */
    __asm__ volatile ("int3");
    kprintf("Back in kmain after the breakpoint.\n");

    /* Test 2: read from address 0, which is not mapped. This page faults. */
    volatile uint64_t *bad = (volatile uint64_t *)0;
    kprintf("Reading %p...\n", (void *)bad);
    uint64_t value = *bad;
    kprintf("This line never prints (value %lu)\n", value);

    halt();
}
