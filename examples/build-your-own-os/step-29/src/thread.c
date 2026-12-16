#include <stdbool.h>
#include "thread.h"
#include "lock.h"
#include "heap.h"
#include "string.h"
#include "print.h"
#include "gdt.h"
#include "vmm.h"

#define STACK_SIZE 16384
#define TIME_SLICE 5            /* ticks: 50 ms at 100 Hz */

/* In switch.asm. */
void switch_context(uint64_t *old_rsp, uint64_t new_rsp);

static struct thread *current;  /* the thread on the CPU            */
static struct thread *last;     /* the newest thread in the ring    */
static int next_id;
static int slice_left = TIME_SLICE;
static volatile bool need_switch;

static struct thread *idle;     /* runs when nobody else can     */
static uint64_t now_tick;       /* the timer's tick count        */

static void idle_main(void *arg);

void threads_init(void) {
    struct thread *t = kmalloc(sizeof(struct thread));
    memset(t, 0, sizeof(*t));
    t->id = next_id++;
    memcpy(t->name, "main", 5);
    t->state = THREAD_RUNNING;
    t->next = t;                /* a ring of one */
    current = last = t;
    /* No stack to set up: main already runs on the stack Limine gave us. */

    idle = thread_create("idle", idle_main, NULL);
}

struct thread *thread_current(void) {
    return current;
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

    /* Find the next thread in the ring that is ready to run. The idle
       thread only gets a turn when no other thread can run. */
    struct thread *old = current;
    struct thread *next = NULL;
    for (struct thread *t = old->next; t != old; t = t->next) {
        if (t != idle && t->state == THREAD_READY) { next = t; break; }
    }
    if (next == NULL) next = (old->state == THREAD_RUNNING) ? old : idle;
    if (next != old) {
        if (old->state == THREAD_RUNNING) old->state = THREAD_READY;
        next->state = THREAD_RUNNING;
        current = next;
        /* If this thread is interrupted in user mode, the CPU will switch
           to the top of its own kernel stack. (main has no stack of ours,
           but it never runs in user mode.) */
        if (next->stack) tss_set_rsp0((uint64_t)next->stack + STACK_SIZE);
        /* Load the next thread's address space, unless it is already loaded
           (writing CR3 flushes the TLB, which costs time). */
        uint64_t space = next->address_space ? next->address_space : vmm_kernel_space();
        uint64_t loaded;
        __asm__ volatile ("mov %%cr3, %0" : "=r"(loaded));
        if (loaded != space) __asm__ volatile ("mov %0, %%cr3" : : "r"(space) : "memory");
        switch_context(&old->rsp, next->rsp);
        /* We get here when another thread switches back to `old`. */
    }
    interrupts_restore(flags);
}

void scheduler_tick(uint64_t now) {
    now_tick = now;
    if (current == NULL) return;        /* threads_init has not run yet */
    current->cpu_ticks++;
    if (--slice_left <= 0) need_switch = true;

    /* Wake every sleeping thread whose time has come. */
    struct thread *t = current;
    do {
        if (t->state == THREAD_SLEEPING && now >= t->wake_tick) {
            t->state = THREAD_READY;
            if (current == idle) need_switch = true;   /* don't keep it waiting */
        }
        t = t->next;
    } while (t != current);
}

void thread_sleep(uint64_t ms) {
    uint64_t flags = interrupts_off();
    current->wake_tick = now_tick + (ms + 9) / 10;    /* 10 ms per tick, rounded up */
    current->state = THREAD_SLEEPING;
    thread_yield();
    interrupts_restore(flags);
}

void thread_block(void) {
    current->state = THREAD_BLOCKED;
    thread_yield();
}

void thread_unblock(struct thread *t) {
    uint64_t flags = interrupts_off();
    if (t->state == THREAD_BLOCKED) {
        t->state = THREAD_READY;
        if (current == idle) need_switch = true;
    }
    interrupts_restore(flags);
}

/* Free the stacks and records of finished threads. Only the idle thread
   calls this, so it never frees the stack it is running on. */
static void reap_dead_threads(void) {
    uint64_t flags = interrupts_off();
    struct thread *prev = current;
    struct thread *t = current->next;
    while (t != current) {
        struct thread *following = t->next;
        if (t->state == THREAD_DEAD) {
            prev->next = following;             /* unlink it from the ring */
            if (last == t) last = prev;
            if (t->address_space) vmm_free_address_space(t->address_space);
            for (int i = 0; i < MAX_FILES; i++) kfree(t->files[i]);   /* files left open */
            kfree(t->input);                    /* piped input it did not read */
            kfree(t->stack);
            kfree(t);
        } else {
            prev = t;
        }
        t = following;
    }
    interrupts_restore(flags);
}

/* The idle thread: tidy up, then sleep the CPU until the next interrupt. */
static void idle_main(void *arg) {
    (void)arg;
    for (;;) {
        reap_dead_threads();
        __asm__ volatile ("hlt");
    }
}

void thread_preempt(void) {
    if (need_switch) thread_yield();
}

void thread_exit(void) {
    current->state = THREAD_DEAD;
    thread_yield();
    for (;;) __asm__ volatile ("hlt");   /* never reached: nobody runs a dead thread */
}

bool thread_exists(int id) {
    uint64_t flags = interrupts_off();
    bool found = false;
    struct thread *t = current;
    do {
        if (t->id == id && t->state != THREAD_DEAD) found = true;
        t = t->next;
    } while (t != current);
    interrupts_restore(flags);
    return found;
}

bool thread_kill(int id) {
    uint64_t flags = interrupts_off();
    bool killed = false;
    struct thread *t = current->next;            /* never the running thread */
    while (t != current) {
        /* Only user programs: kernel threads may be holding things that
           would never be given back. A user thread that is not running is
           ready, asleep in a system call, or waiting for its turn, and
           holds no locks (spinlocks keep interrupts off), so it is safe
           to stop it where it is. */
        /* A program waiting in a keyboard read is blocked inside the
           keyboard driver, which would wake it after it was freed. It
           sees the Ctrl+C itself and ends (see syscall.c). */
        if (t->id == id && t->address_space != 0 && t->state != THREAD_DEAD &&
            !t->reading_keyboard) {
            t->state = THREAD_DEAD;              /* the idle thread frees it */
            killed = true;
            break;
        }
        t = t->next;
    }
    interrupts_restore(flags);
    return killed;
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
    static const char *names[] = { "ready   ", "running ", "sleeping", "blocked ", "dead    " };
    uint64_t flags = interrupts_off();   /* keep the ring still while we walk it */
    struct thread *t = current;
    do {
        kprintf("  %2d  %s  %5lu ticks  %s\n", t->id, names[t->state], t->cpu_ticks, t->name);
        t = t->next;
    } while (t != current);
    interrupts_restore(flags);
}
