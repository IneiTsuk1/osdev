#include "tlb.h"
#include "smpcall.h"
#include "memory.h"

struct range {
    uint64_t start, end;
};

static uint64_t shootdowns;

/* Forget the TLB entries for a range of pages, on the CPU that runs this. */
static void flush_range(void *arg) {
    const struct range *r = arg;
    if ((r->end - r->start) / PAGE_SIZE > 32) {
        /* Many pages: reloading CR3 flushes the whole TLB at once (our
           pages are not marked "global", so it drops them all). */
        uint64_t cr3;
        __asm__ volatile ("mov %%cr3, %0; mov %0, %%cr3" : "=r"(cr3) : : "memory");
        return;
    }
    for (uint64_t page = r->start; page < r->end; page += PAGE_SIZE) {
        __asm__ volatile ("invlpg (%0)" : : "r"(page) : "memory");
    }
}

void tlb_shootdown(uint64_t start, uint64_t end) {
    struct range r = { start, end };
    flush_range(&r);                    /* this CPU */
    smp_call_others(flush_range, &r);   /* every other CPU, and wait for them */
    __atomic_fetch_add(&shootdowns, 1, __ATOMIC_RELAXED);
}

uint64_t tlb_shootdown_count(void) {
    return shootdowns;
}
