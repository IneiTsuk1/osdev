#include <stdbool.h>
#include "thread.h"
#include "heap.h"
#include "string.h"
#include "print.h"

#define STACK_SIZE 16384
#define TIME_SLICE 5            /* ticks: 50 ms at 100 Hz */

/* In switch.asm. */
void switch_context(uint64_t *old_rsp, uint64_t new_rsp);

static struct thread *current;  /* the thread on the CPU            */
static struct thread *last;     /* the newest thread in the ring    */
static int next_id;
static int slice_left = TIME_SLICE;
static volatile bool need_switch;

/* Switch interrupts off, and return whether they were on before. */
static uint64_t interrupts_off(void) {
    uint64_t flags;
    __asm__ volatile ("pushfq; pop %0; cli" : "=r"(flags) : : "memory");
    return flags;
}

/* Switch interrupts back on, if they were on when interrupts_off was called. */
static void interrupts_restore(uint64_t flags) {
    if (flags & 0x200) __asm__ volatile ("sti" : : : "memory");   /* bit 9: IF */
}

void threads_init(void) {
    struct thread *t = kmalloc(sizeof(struct thread));
    memset(t, 0, sizeof(*t));
    t->id = next_id++;
    memcpy(t->name, "main", 5);
    t->state = THREAD_RUNNING;
    t->next = t;                /* a ring of one */
    current = last = t;
    /* No stack to set up: main already runs on the stack Limine gave us. */
}

/* Every new thread starts here, on its own stack. */
static void thread_start(void) {
    /* We arrive here from thread_yield, which runs with interrupts off. */
    __asm__ volatile ("sti");
    current->entry(current->arg);
    thread_exit();
}

struct thread *thread_create(const char *name, void (*entry)(void *), void *arg) {
    struct thread *t = kmalloc(sizeof(struct thread));
    void *stack = kmalloc(STACK_SIZE);
    if (t == NULL || stack == NULL) {
        kfree(t);
        kfree(stack);
        return NULL;
    }
    memset(t, 0, sizeof(*t));
    t->id = next_id++;
    size_t length = strlen(name);
    if (length > sizeof(t->name) - 1) length = sizeof(t->name) - 1;
    memcpy(t->name, name, length);
    t->entry = entry;
    t->arg = arg;
    t->stack = stack;

    /* Build the stack so that switch_context's pops and ret "return" into
       thread_start. From the top down: a fake return address (never used),
       the address of thread_start, then 6 zeroed saved registers. */
    uint64_t *sp = (uint64_t *)((uint8_t *)stack + STACK_SIZE);
    *--sp = 0;
    *--sp = (uint64_t)thread_start;
    for (int i = 0; i < 6; i++) *--sp = 0;     /* rbx, rbp, r12-r15 */
    t->rsp = (uint64_t)sp;

    /* Add it to the ring, after the newest thread. The timer must not
       switch threads while the ring is half changed. */
    uint64_t flags = interrupts_off();
    t->state = THREAD_READY;
    t->next = last->next;
    last->next = t;
    last = t;
    interrupts_restore(flags);
    return t;
}

void thread_yield(void) {
    /* No timer interrupt may switch threads while we are switching. */
    uint64_t flags = interrupts_off();
    slice_left = TIME_SLICE;    /* whoever runs next gets a full slice */
    need_switch = false;

    /* Find the next thread in the ring that is ready to run. */
    struct thread *old = current;
    struct thread *next = old->next;
    while (next != old && next->state != THREAD_READY) next = next->next;
    if (next != old) {
        if (old->state == THREAD_RUNNING) old->state = THREAD_READY;
        next->state = THREAD_RUNNING;
        current = next;
        switch_context(&old->rsp, next->rsp);
        /* We get here when another thread switches back to `old`. */
    }
    interrupts_restore(flags);
}

void scheduler_tick(void) {
    if (current == NULL) return;        /* threads_init has not run yet */
    current->cpu_ticks++;
    if (--slice_left <= 0) need_switch = true;
}

void thread_preempt(void) {
    if (need_switch) thread_yield();
}

void thread_exit(void) {
    current->state = THREAD_DEAD;
    thread_yield();
    for (;;) __asm__ volatile ("hlt");   /* never reached: nobody runs a dead thread */
}

int threads_alive(void) {
    uint64_t flags = interrupts_off();
    int count = 0;
    struct thread *t = current;
    do {
        if (t->state != THREAD_DEAD) count++;
        t = t->next;
    } while (t != current);
    interrupts_restore(flags);
    return count;
}

void thread_list(void) {
    static const char *names[] = { "ready  ", "running", "dead   " };
    uint64_t flags = interrupts_off();   /* keep the ring still while we walk it */
    struct thread *t = current;
    do {
        kprintf("  %2d  %s  %5lu ticks  %s\n", t->id, names[t->state], t->cpu_ticks, t->name);
        t = t->next;
    } while (t != current);
    interrupts_restore(flags);
}
