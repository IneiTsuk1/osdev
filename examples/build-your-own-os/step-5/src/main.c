#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "limine.h"
#include "print.h"
#include "serial.h"
#include "console.h"
#include "gdt.h"
#include "idt.h"
#include "memory.h"
#include "pmm.h"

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

/* Ask for the memory map: which physical memory is free to use. */
__attribute__((used, section(".limine_requests")))
static volatile struct limine_memmap_request memmap_request = {
    .id = LIMINE_MEMMAP_REQUEST_ID,
    .revision = 0,
};

/* Ask where the higher half direct map (HHDM) starts. */
__attribute__((used, section(".limine_requests")))
static volatile struct limine_hhdm_request hhdm_request = {
    .id = LIMINE_HHDM_REQUEST_ID,
    .revision = 0,
};

/* Markers so Limine can find all our requests quickly. */
__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t limine_requests_start_marker[] = LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t limine_requests_end_marker[] = LIMINE_REQUESTS_END_MARKER;

uint64_t hhdm_offset;

/* ---- Helpers ------------------------------------------------------------ */

/* Stop the CPU forever. "hlt" sleeps until an interrupt; the loop sends it
   back to sleep if one ever arrives. */
static void halt(void) {
    for (;;) {
        __asm__ volatile ("hlt");
    }
}

/* A readable name for each kind of memory map entry. */
static const char *memmap_type_name(uint64_t type) {
    switch (type) {
    case LIMINE_MEMMAP_USABLE:                 return "Usable";
    case LIMINE_MEMMAP_RESERVED:               return "Reserved";
    case LIMINE_MEMMAP_ACPI_RECLAIMABLE:       return "ACPI reclaimable";
    case LIMINE_MEMMAP_ACPI_NVS:               return "ACPI NVS";
    case LIMINE_MEMMAP_BAD_MEMORY:             return "Bad memory";
    case LIMINE_MEMMAP_BOOTLOADER_RECLAIMABLE: return "Bootloader reclaimable";
    case LIMINE_MEMMAP_EXECUTABLE_AND_MODULES: return "Kernel and modules";
    case LIMINE_MEMMAP_FRAMEBUFFER:            return "Framebuffer";
    case LIMINE_MEMMAP_RESERVED_MAPPED:        return "Reserved (mapped)";
    default:                                   return "Other";
    }
}

static void show_memory_map(struct limine_memmap_response *memmap) {
    uint64_t usable = 0;
    kprintf("\nMemory map (%lu entries):\n", memmap->entry_count);
    for (uint64_t i = 0; i < memmap->entry_count; i++) {
        struct limine_memmap_entry *e = memmap->entries[i];
        kprintf("  %016lx - %016lx  %8lu KiB  %s\n",
                e->base, e->base + e->length, e->length / 1024, memmap_type_name(e->type));
        if (e->type == LIMINE_MEMMAP_USABLE) usable += e->length;
    }
    kprintf("Usable RAM: %lu MiB\n\n", usable / (1024 * 1024));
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
    kprintf("GDT loaded.\n");

    idt_init();
    kprintf("IDT loaded.\n");

    if (memmap_request.response == NULL || hhdm_request.response == NULL) {
        kprintf("Limine did not give us a memory map.\n");
        halt();
    }
    show_memory_map(memmap_request.response);
    hhdm_offset = hhdm_request.response->offset;
    kprintf("HHDM starts at %p\n", (void *)hhdm_offset);

    pmm_init(memmap_request.response);

    /* Try it: take three frames, give one back, and take one again. */
    uint64_t a = pmm_alloc(), b = pmm_alloc(), c = pmm_alloc();
    kprintf("Allocated frames %p, %p, %p\n", (void *)a, (void *)b, (void *)c);
    pmm_free(b);
    uint64_t d = pmm_alloc();
    kprintf("Freed %p, then allocated %p\n", (void *)b, (void *)d);

    /* A frame is real memory: write to it through the HHDM and read it back. */
    uint64_t *test = phys_to_virt(a);
    *test = 0x1234567890ABCDEF;
    kprintf("Frame %p holds %lx\n", (void *)a, *test);

    halt();
}
