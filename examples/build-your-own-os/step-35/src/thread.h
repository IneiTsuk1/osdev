#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "path.h"

#define MAX_FILES 8              /* open files per thread         */
#define ARGS_MAX  64             /* bytes of arguments, with '\0'  */
#define ENV_MAX   512            /* bytes of exported variables    */

struct open_file;                /* defined in syscall.c          */

enum thread_state {
    THREAD_READY,       /* waiting for its turn on the CPU */
    THREAD_RUNNING,     /* on the CPU right now            */
    THREAD_SLEEPING,    /* waiting for a time to pass      */
    THREAD_BLOCKED,     /* waiting for an event, such as a key press */
    THREAD_DEAD,        /* finished, waiting to be cleaned up */
};

struct thread {
    uint64_t rsp;               /* saved stack pointer while not running */
    int id;
    char name[16];
    enum thread_state state;
    uint64_t cpu_ticks;         /* timer ticks spent running */
    uint64_t wake_tick;         /* when a sleeping thread wakes up */
    uint64_t address_space;     /* its CR3 value; 0 means the kernel's */
    void (*entry)(void *);      /* the function the thread runs */
    void *arg;
    void *stack;                /* its stack, from kmalloc */
    struct open_file *files[MAX_FILES];   /* a user program's open files */
    char args[ARGS_MAX];        /* the text after the program's name */
    char cwd[PATH_MAX];         /* its working directory, for relative paths */
    /* Standard input and output, for a program the shell runs (step 34). */
    struct thread *prints_for;  /* print as this thread (the shell); NULL: screen */
    char *input;                /* what came down a pipe, from kmalloc, or NULL */
    uint64_t input_length, input_offset;
    bool keyboard_input;        /* no pipe: read standard input from the keyboard */
    bool reading_keyboard;      /* inside a keyboard read now: let it end itself */
    int *exit_code;             /* where exit() puts its code, or NULL */
    char env[ENV_MAX];          /* exported variables: "NAME=value\n" lines */
    struct thread *next;        /* all threads form a ring */
};

/* Turn the code that is running now (kmain) into thread 0, "main",
   and start the idle thread. */
void threads_init(void);

/* The thread that is running now. */
struct thread *thread_current(void);

/* Let other threads run for at least `ms` milliseconds. */
void thread_sleep(uint64_t ms);

/* Stop running until thread_unblock is called. Call with interrupts off,
   after recording somewhere that this thread is waiting. */
void thread_block(void);

/* Make a blocked thread ready to run again. Safe to call from interrupts. */
void thread_unblock(struct thread *t);

/* Start a new thread that runs entry(arg). Returns NULL if out of memory. */
struct thread *thread_create(const char *name, void (*entry)(void *), void *arg);

/* Give the CPU to the next ready thread. Returns when it is our turn again. */
void thread_yield(void);

/* End the running thread. Called automatically when its function returns. */
__attribute__((noreturn)) void thread_exit(void);

/* Called by the timer on every tick: counts CPU time and decides when
   the running thread's time slice is used up. */
void scheduler_tick(uint64_t now);

/* Called at the end of every hardware interrupt: switch threads if the
   time slice is used up. */
void thread_preempt(void);

/* Is the thread with this id still alive (not finished)? */
bool thread_exists(int id);

/* Stop the user program running in thread `id` (as Ctrl+C does).
   False if there is no such user thread. */
bool thread_kill(int id);

/* How many threads have not finished yet. */
int threads_alive(void);

/* Print a line for every thread. */
void thread_list(void);
