#pragma once
#include <stdint.h>

/* Switch interrupts off, and return the old flags so they can be restored. */
static inline uint64_t interrupts_off(void) {
    uint64_t flags;
    __asm__ volatile ("pushfq; pop %0; cli" : "=r"(flags) : : "memory");
    return flags;
}

/* Switch interrupts back on, if they were on when interrupts_off was called. */
static inline void interrupts_restore(uint64_t flags) {
    if (flags & 0x200) __asm__ volatile ("sti" : : : "memory");   /* bit 9: IF */
}

/* A spinlock: only one thread at a time can hold it. While it is held,
   interrupts are off, so the timer cannot switch to another thread. */
struct lock {
    volatile int locked;
    uint64_t flags;             /* the interrupt flag from before acquiring */
};

static inline void lock_acquire(struct lock *lock) {
    uint64_t flags = interrupts_off();
    /* Atomically set locked = 1 and get the old value. If it was already 1,
       someone else holds the lock: wait. (On one CPU this never spins, but
       it is what makes the lock correct once there are more CPUs.) */
    while (__atomic_exchange_n(&lock->locked, 1, __ATOMIC_ACQUIRE)) {
        __asm__ volatile ("pause");
    }
    lock->flags = flags;
}

static inline void lock_release(struct lock *lock) {
    uint64_t flags = lock->flags;
    __atomic_store_n(&lock->locked, 0, __ATOMIC_RELEASE);
    interrupts_restore(flags);
}
