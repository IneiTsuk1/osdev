#include <stdbool.h>
#include "thread.h"
#include "lock.h"
#include "heap.h"
#include "string.h"
#include "print.h"
#include "gdt.h"
#include "vmm.h"
#include "cpu.h"
#include "lapic.h"

#define STACK_SIZE 16384
#define TIME_SLICE 5            /* ticks: 50 ms at 100 Hz */

/* In switch.asm. */
void switch_context(uint64_t *old_rsp, uint64_t new_rsp);

/* One lock for everything the CPUs share in the scheduler: the ring of
   threads, every thread's state, next_id and now_tick. Each CPU's own
   current, idle, slice_left and need_switch are in its struct cpu. */
static struct lock sched_lock;
static struct thread *first;    /* main: the ring starts here, and it never ends */
static struct thread *last;     /* the newest thread in the ring */
static int next_id;
static uint64_t now_tick;       /* the PIT's tick count */
static bool started;            /* has threads_init run? */

static void idle_main(void *arg);

struct thread *thread_current(void) {
    /* kprintf asks before GS is set up: don't read through it then. */
    if (!started) return NULL;
    /* Interrupts off between the two reads: if the timer moved this thread
       to another CPU in between, we would read that CPU's thread. */
    uint64_t flags = interrupts_off();
    struct thread *t = cpu_current()->current;
    interrupts_restore(flags);
    return t;
}

/* Every new thread starts here, on its own stack. */
static void thread_entry(void) {
    /* We arrive from schedule(), on whichever CPU picked us, holding
       sched_lock with interrupts off: the old thread's switch is done, so
       let the other CPUs into the scheduler again. */
    spin_unlock(&sched_lock);
    __asm__ volatile ("sti");
    struct thread *t = thread_current();
    t->entry(t->arg);
    thread_exit();
}

/* Make a thread record and stack. Not in the ring yet, and no id. */
static struct thread *new_thread(const char *name, void (*entry)(void *), void *arg) {
    struct thread *t = kmalloc(sizeof(struct thread));
    void *stack = kmalloc(STACK_SIZE);
    if (t == NULL || stack == NULL) {
        kfree(t);
        kfree(stack);
        return NULL;
    }
    memset(t, 0, sizeof(*t));
    size_t length = strlen(name);
    if (length > sizeof(t->name) - 1) length = sizeof(t->name) - 1;
    memcpy(t->name, name, length);
    t->entry = entry;
    t->arg = arg;
    t->stack = stack;

    /* Build the stack so that switch_context's pops and ret "return" into
       thread_entry. From the top down: a fake return address (never used),
       the address of thread_entry, then 6 zeroed saved registers. */
    uint64_t *sp = (uint64_t *)((uint8_t *)stack + STACK_SIZE);
    *--sp = 0;
    *--sp = (uint64_t)thread_entry;
    for (int i = 0; i < 6; i++) *--sp = 0;     /* rbx, rbp, r12-r15 */
    t->rsp = (uint64_t)sp;
    return t;
}

/* A thread record for the code that is running right now. */
static struct thread *thread_for_running_code(const char *name, int id) {
    struct thread *t = kmalloc(sizeof(struct thread));
    memset(t, 0, sizeof(*t));
    t->id = id;
    memcpy(t->name, name, strlen(name) + 1);
    t->state = THREAD_RUNNING;
    t->cpu = cpu_current()->index;
    return t;
}

void threads_init(void) {
    struct cpu *c = cpu_current();
    struct thread *t = thread_for_running_code("main", next_id++);
    t->next = t;                /* a ring of one */
    first = last = t;
    /* No stack to set up: main already runs on the stack Limine gave us. */

    /* Each CPU has its own idle thread, outside the ring: no other CPU
       may run it. */
    c->idle = new_thread("idle", idle_main, NULL);
    c->idle->id = -1;
    c->slice_left = TIME_SLICE;
    c->current = t;             /* from now on, the scheduler is working */
    started = true;
}

void threads_run_ap(void) {
    /* The code running now (ap_main, on the stack smp_init gave this CPU)
       becomes this CPU's idle thread. Its stack is the CPU's, not ours to free. */
    struct cpu *c = cpu_current();
    struct thread *t = thread_for_running_code("idle", -1);
    c->idle = t;
    c->slice_left = TIME_SLICE;
    c->current = t;
    idle_main(NULL);
    __builtin_unreachable();
}

/* A thread has just become ready. If a CPU is idle, get it to run the
   thread now instead of at its next timer tick. Called with sched_lock held. */
static void wake_a_cpu(void) {
    struct cpu *me = cpu_current();
    if (me->current == me->idle) {      /* we are idle: switch after this interrupt */
        me->need_switch = true;
        return;
    }
    for (int i = 0; i < cpu_count; i++) {
        struct cpu *c = &cpus[i];
        if (c != me && c->idle != NULL && c->current == c->idle) {
            lapic_send_ipi(c->lapic_id, IPI_VECTOR);   /* see ipi_received */
            return;
        }
    }
}

struct thread *thread_create_paused(const char *name, void (*entry)(void *), void *arg) {
    struct thread *t = new_thread(name, entry, arg);
    if (t == NULL) return NULL;
    lock_acquire(&sched_lock);
    t->id = next_id++;
    t->state = THREAD_NEW;      /* in the ring, but no CPU will pick it */
    t->next = last->next;       /* add it after the newest thread */
    last->next = t;
    last = t;
    lock_release(&sched_lock);
    return t;
}

void thread_resume(struct thread *t) {
    lock_acquire(&sched_lock);
    if (t->state == THREAD_NEW) {
        t->state = THREAD_READY;
        wake_a_cpu();
    }
    lock_release(&sched_lock);
}

void thread_discard(struct thread *t) {
    lock_acquire(&sched_lock);
    if (t->state == THREAD_NEW) t->state = THREAD_DEAD;
    lock_release(&sched_lock);
}

int thread_create(const char *name, void (*entry)(void *), void *arg) {
    struct thread *t = thread_create_paused(name, entry, arg);
    if (t == NULL) return -1;
    int id = t->id;             /* read it before the thread can run */
    thread_resume(t);
    return id;
}

/* Pick the next thread for this CPU and switch to it. Call with sched_lock
   held and interrupts off. It returns in the OLD thread, when some CPU
   (maybe a different one) switches back to it, holding sched_lock again:
   the lock is handed from thread to thread across the switch. */
static void schedule(void) {
    struct cpu *c = cpu_current();
    struct thread *old = c->current;
    c->slice_left = TIME_SLICE;     /* whoever runs next gets a full slice */
    c->need_switch = false;

    /* Find a ready thread, starting after the old one so threads take
       turns. (The idle thread is not in the ring: start at the beginning.) */
    struct thread *start = (old == c->idle) ? first : old->next;
    struct thread *next = NULL;
    struct thread *t = start;
    do {
        if (t->state == THREAD_READY) { next = t; break; }
        t = t->next;
    } while (t != start);
    if (next == NULL) next = (old->state == THREAD_RUNNING) ? old : c->idle;
    if (next == old) return;

    /* `old` becomes READY, and another CPU may want it. That CPU has to
       wait for sched_lock, which we keep until old's registers are saved. */
    if (old->state == THREAD_RUNNING) old->state = THREAD_READY;
    next->state = THREAD_RUNNING;
    next->cpu = c->index;
    c->current = next;
    /* If this thread is interrupted in user mode, this CPU will switch to
       the top of its own kernel stack. (main and the AP idle threads have
       no stack of ours, but they never run in user mode.) */
    if (next->stack) tss_set_rsp0((uint64_t)next->stack + STACK_SIZE);
    /* Load the next thread's address space, unless it is already loaded
       (writing CR3 flushes this CPU's TLB, which costs time). */
    uint64_t space = next->address_space ? next->address_space : vmm_kernel_space();
    uint64_t loaded;
    __asm__ volatile ("mov %%cr3, %0" : "=r"(loaded));
    if (loaded != space) __asm__ volatile ("mov %0, %%cr3" : : "r"(space) : "memory");
    switch_context(&old->rsp, next->rsp);
    /* Back in `old`, perhaps on another CPU: `c` may be the wrong CPU now. */
}

void thread_yield(void) {
    uint64_t flags = interrupts_off();
    spin_lock(&sched_lock);
    schedule();
    spin_unlock(&sched_lock);   /* the lock we got back from whoever switched to us */
    interrupts_restore(flags);
}

void scheduler_tick(uint64_t now) {
    if (cpu_current()->current == NULL) return;    /* threads_init has not run yet */
    spin_lock(&sched_lock);                         /* interrupts are already off */
    now_tick = now;
    /* Wake every sleeping thread whose time has come. */
    struct thread *t = first;
    do {
        if (t->state == THREAD_SLEEPING && now >= t->wake_tick) {
            t->state = THREAD_READY;
            wake_a_cpu();
        }
        t = t->next;
    } while (t != first);
    spin_unlock(&sched_lock);
}

void scheduler_tick_cpu(void) {
    /* Only this CPU touches its own slice_left and need_switch, and its
       current thread's cpu_ticks, so no lock is needed here. */
    struct cpu *c = cpu_current();
    if (c->current == NULL) return;
    if (c->current == c->idle) {
        c->idle_ticks++;
        return;
    }
    c->current->cpu_ticks++;
    if (--c->slice_left <= 0) c->need_switch = true;
}

void thread_sleep(uint64_t ms) {
    uint64_t flags = interrupts_off();
    spin_lock(&sched_lock);
    struct thread *t = cpu_current()->current;
    t->wake_tick = now_tick + (ms + 9) / 10;    /* 10 ms per tick, rounded up */
    t->state = THREAD_SLEEPING;
    schedule();
    spin_unlock(&sched_lock);
    interrupts_restore(flags);
}

void thread_block(void) {
    uint64_t flags = interrupts_off();
    spin_lock(&sched_lock);
    struct thread *t = cpu_current()->current;
    if (t->wakeup_pending) {
        t->wakeup_pending = false;      /* the wake-up already came: don't wait */
    } else {
        t->state = THREAD_BLOCKED;
        schedule();
    }
    spin_unlock(&sched_lock);
    interrupts_restore(flags);
}

void thread_unblock(struct thread *t) {
    lock_acquire(&sched_lock);
    if (t->state == THREAD_BLOCKED) {
        t->state = THREAD_READY;
        wake_a_cpu();
    } else if (t->state != THREAD_DEAD) {
        /* It has not blocked yet: it is on its way to thread_block, on
           another CPU. Leave it a note, or it would wait forever. */
        t->wakeup_pending = true;
    }
    lock_release(&sched_lock);
}

/* Free the stacks and records of finished threads. A DEAD thread in the
   ring is not running anywhere: thread_exit switches away while holding
   sched_lock, so by the time we get the lock, it is off its CPU. */
static void reap_dead_threads(void) {
    struct thread *dead = NULL;
    lock_acquire(&sched_lock);
    struct thread *prev = first;        /* first is main, which never ends */
    struct thread *t = first->next;
    while (t != first) {
        struct thread *following = t->next;
        if (t->state == THREAD_DEAD) {
            prev->next = following;             /* unlink it from the ring */
            if (last == t) last = prev;
            t->next = dead;                     /* and keep it for below */
            dead = t;
        } else {
            prev = t;
        }
        t = following;
    }
    lock_release(&sched_lock);

    /* Freeing takes other locks (the heap, the PMM): do it after letting
       go of sched_lock, so the other CPUs are not kept waiting. */
    while (dead) {
        struct thread *following = dead->next;
        if (dead->address_space) vmm_free_address_space(dead->address_space);
        for (int i = 0; i < MAX_FILES; i++) kfree(dead->files[i]);   /* files left open */
        kfree(dead->input);                     /* piped input it did not read */
        kfree(dead->stack);
        kfree(dead);
        dead = following;
    }
}

/* The idle thread: tidy up, then sleep the CPU until the next interrupt. */
static void idle_main(void *arg) {
    (void)arg;
    for (;;) {
        reap_dead_threads();
        __asm__ volatile ("sti; hlt");
    }
}

void thread_preempt(void) {
    struct cpu *c = cpu_current();
    if (c->current == NULL) return;
    if (c->current->kill_pending) thread_exit();   /* killed from another CPU */
    if (c->need_switch) thread_yield();
}

void thread_exit(void) {
    __asm__ volatile ("cli");
    spin_lock(&sched_lock);
    cpu_current()->current->state = THREAD_DEAD;
    schedule();
    for (;;) __asm__ volatile ("hlt");   /* never reached: nobody runs a dead thread */
}

bool thread_exists(int id) {
    lock_acquire(&sched_lock);
    bool found = false;
    struct thread *t = first;
    do {
        if (t->id == id && t->state != THREAD_DEAD) found = true;
        t = t->next;
    } while (t != first);
    lock_release(&sched_lock);
    return found;
}

bool thread_kill(int id) {
    lock_acquire(&sched_lock);
    bool killed = false;
    struct thread *t = first;
    do {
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
            if (t->state == THREAD_RUNNING) {
                /* Running on another CPU (we are the one running here).
                   Its stack is in use, so it cannot be freed now: ask it
                   to end itself at its next interrupt (thread_preempt),
                   which its timer sends within 10 ms. */
                t->kill_pending = true;
            } else {
                t->state = THREAD_DEAD;          /* the idle thread frees it */
            }
            killed = true;
            break;
        }
        t = t->next;
    } while (t != first);
    lock_release(&sched_lock);
    return killed;
}

int threads_alive(void) {
    lock_acquire(&sched_lock);
    int count = 0;
    struct thread *t = first;
    do {
        if (t->state != THREAD_DEAD) count++;
        t = t->next;
    } while (t != first);
    lock_release(&sched_lock);
    return count;
}

void thread_list(void) {
    /* Padded by hand to the width of "running on CPU N": kprintf has no %-16s. */
    static const char *names[] = { "ready           ", "running         ", "sleeping        ",
                                   "blocked         ", "dead            ", "new             " };
    lock_acquire(&sched_lock);          /* keep the ring still while we walk it */
    struct thread *t = first;
    do {
        if (t->state == THREAD_RUNNING) {
            kprintf("  %2d  running on CPU %d  %5lu ticks  %s\n", t->id, t->cpu, t->cpu_ticks, t->name);
        } else {
            kprintf("  %2d  %s  %5lu ticks  %s\n", t->id, names[t->state], t->cpu_ticks, t->name);
        }
        t = t->next;
    } while (t != first);
    lock_release(&sched_lock);
}

void thread_running_on(int cpu, char *name) {
    lock_acquire(&sched_lock);          /* so the thread cannot end while we copy */
    struct thread *t = cpus[cpu].current;
    const char *from = t ? t->name : "-";
    size_t length = strlen(from);
    memcpy(name, from, length + 1);     /* names are at most 15 characters */
    lock_release(&sched_lock);
}
