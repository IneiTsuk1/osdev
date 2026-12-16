#include "nmi.h"
#include "cpu.h"
#include "lapic.h"
#include "thread.h"
#include "print.h"
#include "string.h"
#include "lock.h"

#define CR4_FSGSBASE (1ull << 16)

bool fsgsbase_on;

/* What nmi_entry (nmi.asm) saved: the 15 registers it pushed, then the
   frame the CPU pushed. */
struct nmi_frame {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    uint64_t rbp, rdi, rsi, rdx, rcx, rbx, rax;
    uint64_t rip, cs, rflags, rsp, ss;
};

/* What each CPU found when its NMI arrived. The NMI handler only fills
   this in: printing could deadlock, if the NMI interrupted code that
   holds the console lock. The CPU that asked prints it. */
struct nmi_report {
    volatile bool wanted;       /* set by the asking CPU   */
    volatile bool done;         /* set by the handler      */
    uint64_t rip;
    bool user_mode;
    bool interrupts_on;
    uint64_t gs_before;         /* the GS base that was loaded */
    int thread_id;
    char thread_name[16];
};

static struct nmi_report reports[MAX_CPUS];

void fsgsbase_init_cpu(bool use) {
    uint32_t eax, ebx, ecx, edx;
    __asm__ volatile ("cpuid" : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx) : "a"(7), "c"(0));
    uint64_t cr4;
    __asm__ volatile ("mov %%cr4, %0" : "=r"(cr4));
    if (use && (ebx & 1)) cr4 |= CR4_FSGSBASE;
    else cr4 &= ~CR4_FSGSBASE;
    __asm__ volatile ("mov %0, %%cr4" : : "r"(cr4));
    fsgsbase_on = (cr4 & CR4_FSGSBASE) != 0;
}

/* Called by nmi_entry, with the kernel's GS loaded. Keep it short, and
   take no locks: the NMI may have interrupted their holder. */
void nmi_handler(struct nmi_frame *frame, uint64_t gs_before) {
    struct cpu *c = cpu_current();
    c->nmis++;
    struct nmi_report *r = &reports[c->index];
    if (!r->wanted) return;     /* not ours to report (QEMU's monitor can send them too) */
    r->rip = frame->rip;
    r->user_mode = (frame->cs & 3) == 3;
    r->interrupts_on = (frame->rflags & (1 << 9)) != 0;
    r->gs_before = gs_before;
    struct thread *t = c->current;
    r->thread_id = t ? t->id : -1;
    memcpy(r->thread_name, t ? t->name : "?", sizeof(r->thread_name));
    r->wanted = false;
    __atomic_store_n(&r->done, true, __ATOMIC_RELEASE);
}

/* Time stamp counter ticks in a millisecond, measured by nmi_report_all.
   With interrupts off we cannot count timer ticks, but the TSC still runs. */
static uint64_t tsc_per_ms;

static uint64_t rdtsc(void) {
    uint32_t low, high;
    __asm__ volatile ("rdtsc" : "=a"(low), "=d"(high));
    return ((uint64_t)high << 32) | low;
}

/* nmi hang: a kernel thread that switches interrupts off and spins. A
   normal interrupt cannot reach its CPU; an NMI can. */
static volatile bool hang_started, hang_release;

static void hang_thread(void *arg) {
    (void)arg;
    __asm__ volatile ("cli");
    hang_started = true;
    /* Spin until released, but never longer than 3 seconds. */
    uint64_t start = rdtsc();
    while (!hang_release && rdtsc() - start < 3000 * tsc_per_ms) { }
    __asm__ volatile ("sti");
}

void nmi_report_all(bool hang) {
    if (tsc_per_ms == 0) {                  /* measure it once, against the timer */
        uint64_t start = rdtsc();
        thread_sleep(100);
        tsc_per_ms = (rdtsc() - start) / 100;
    }
    if (hang) {
        hang_started = hang_release = false;
        thread_create("hang", hang_thread, NULL);
        /* Wait without sleeping: while we run, this CPU is busy, so the
           thread goes to (or is stolen by) another one. */
        uint64_t start = rdtsc();
        while (!hang_started && rdtsc() - start < 1000 * tsc_per_ms) { }
        if (!hang_started) kprintf("The hang thread did not start; carrying on.\n");
    }

    uint64_t flags = interrupts_off();      /* stay on this CPU */
    struct cpu *me = cpu_current();
    for (int i = 0; i < cpu_count; i++) {
        if (&cpus[i] == me || !cpus[i].online) continue;
        reports[i].done = false;
        reports[i].wanted = true;
        lapic_send_nmi(cpus[i].lapic_id);
    }
    /* Wait for the answers: an NMI cannot be held off, so they come at
       once (we give them 100 ms). */
    uint64_t start = rdtsc();
    while (rdtsc() - start < 100 * tsc_per_ms) {
        bool all = true;
        for (int i = 0; i < cpu_count; i++) {
            if (&cpus[i] != me && cpus[i].online && !__atomic_load_n(&reports[i].done, __ATOMIC_ACQUIRE)) all = false;
        }
        if (all) break;
    }
    int my_index = me->index;
    interrupts_restore(flags);
    hang_release = true;

    kprintf("NMI entry: %s\n", fsgsbase_on ? "FSGSBASE: save the GS base, load the kernel's"
                                           : "read IA32_GS_BASE, swapgs if it is not the kernel's");
    for (int i = 0; i < cpu_count; i++) {
        if (!cpus[i].online) continue;
        if (i == my_index) {
            kprintf("  CPU %d: sent the NMIs\n", i);
            continue;
        }
        struct nmi_report *r = &reports[i];
        if (!r->done) {
            kprintf("  CPU %d: did not answer\n", i);
            continue;
        }
        kprintf("  CPU %d: %s at %p, ", i, r->user_mode ? "user mode" : "kernel", (void *)r->rip);
        if (r->thread_id < 0) kprintf("idle");          /* idle threads have no id */
        else kprintf("thread %d (%s)", r->thread_id, r->thread_name);
        kprintf(", interrupts %s\n", r->interrupts_on ? "on" : "OFF");
        kprintf("         GS base was %p: %s\n", (void *)r->gs_before,
                r->gs_before == (uint64_t)&cpus[i] ? "the kernel's" : "the program's");
    }
}
