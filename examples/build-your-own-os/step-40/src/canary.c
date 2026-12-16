#include <stdbool.h>
#include "canary.h"
#include "print.h"
#include "thread.h"

/* The value the compiler's checks compare against. Until canary_init runs
   it is this fixed number, which an attacker could look up. */
uint64_t __stack_chk_guard = 0x2f8a6c1d9e3b5a70;

/* Does the CPU have RDRAND? CPUID leaf 1, ECX bit 30. */
static bool have_rdrand(void) {
    uint32_t eax, ebx, ecx, edx;
    __asm__ volatile ("cpuid" : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx) : "a"(1), "c"(0));
    return ecx & (1u << 30);
}

/* RDRAND asks the CPU's own random number generator. It sets the carry
   flag when it worked; it can fail for a moment, so try a few times. */
static bool rdrand(uint64_t *value) {
    for (int i = 0; i < 10; i++) {
        bool ok;
        __asm__ volatile ("rdrand %0" : "=r"(*value), "=@ccc"(ok));
        if (ok) return true;
    }
    return false;
}

static uint64_t rdtsc(void) {
    uint32_t low, high;
    __asm__ volatile ("rdtsc" : "=a"(low), "=d"(high));
    return ((uint64_t)high << 32) | low;
}

/* No canary in here: it changes the value a check would compare with. */
__attribute__((no_stack_protector)) const char *canary_init(void) {
    uint64_t value;
    const char *source = "RDRAND";
    if (!have_rdrand() || !rdrand(&value)) {
        /* Weak fallback: the time-stamp counter, which an attacker could
           guess roughly. Mixed so that nearby counts differ a lot. */
        value = rdtsc() * 0x9E3779B97F4A7C15ull;
        source = "the time-stamp counter (weak: no RDRAND on this CPU)";
    }
    /* Make the lowest byte zero, as Linux and glibc do. The canary is the
       first byte an overflow upwards reaches, and string functions stop at
       a zero byte, so a string copy can neither write the whole canary
       back nor print it out. */
    __stack_chk_guard = value & ~0xFFull;
    return source;
}

/* Called by the compiler's check when a canary has changed: a buffer
   overflow has written over this function's stack frame, perhaps its
   return address too. Returning is not safe, so never return. */
__attribute__((noreturn)) void __stack_chk_fail(void) {
    struct thread *t = thread_current();
    kprintf_error("\n[kernel] thread %d (%s): stack smashing detected, a canary was overwritten\n",
                  t->id, t->name);
    if (t->id > 0 && t->mutexes_held == 0) {     /* not main or an idle thread */
        kprintf_error("[kernel] ending the thread.\n");
        thread_exit();
    }
    kprintf_error("*** KERNEL PANIC: stack smashed in a thread we cannot end ***\nSystem halted.\n");
    for (;;) __asm__ volatile ("cli; hlt");
}
