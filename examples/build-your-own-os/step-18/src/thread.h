#pragma once
#include <stdint.h>

enum thread_state {
    THREAD_READY,       /* waiting for its turn on the CPU */
    THREAD_RUNNING,     /* on the CPU right now            */
    THREAD_DEAD,        /* finished                        */
};

struct thread {
    uint64_t rsp;               /* saved stack pointer while not running */
    int id;
    char name[16];
    enum thread_state state;
    uint64_t cpu_ticks;         /* timer ticks spent running */
    void (*entry)(void *);      /* the function the thread runs */
    void *arg;
    void *stack;                /* its stack, from kmalloc */
    struct thread *next;        /* all threads form a ring */
};

/* Turn the code that is running now (kmain) into thread 0, "main". */
void threads_init(void);

/* Start a new thread that runs entry(arg). Returns NULL if out of memory. */
struct thread *thread_create(const char *name, void (*entry)(void *), void *arg);

/* Give the CPU to the next ready thread. Returns when it is our turn again. */
void thread_yield(void);

/* End the running thread. Called automatically when its function returns. */
__attribute__((noreturn)) void thread_exit(void);

/* Called by the timer on every tick: counts CPU time and decides when
   the running thread's time slice is used up. */
void scheduler_tick(void);

/* Called at the end of every hardware interrupt: switch threads if the
   time slice is used up. */
void thread_preempt(void);

/* How many threads have not finished yet. */
int threads_alive(void);

/* Print a line for every thread. */
void thread_list(void);
