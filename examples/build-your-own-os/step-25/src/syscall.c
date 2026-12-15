#include <stdbool.h>
#include "syscall.h"
#include "thread.h"
#include "timer.h"
#include "vmm.h"
#include "user.h"
#include "print.h"

#define WRITE_MAX 4096              /* the most one write may print */

/* Is every byte from `address` to `address + length` user memory?
   Never trust a pointer from a user program: it could point into the
   kernel, or at nothing at all. */
static bool user_buffer_ok(uint64_t address, uint64_t length) {
    if (address + length < address) return false;            /* wraps around */
    if (address + length > USER_SPACE_END) return false;     /* kernel half  */
    for (uint64_t page = address & ~0xFFFull; page < address + length; page += 0x1000) {
        if (!vmm_is_user_page(page)) return false;
    }
    return true;
}

static int64_t sys_write(uint64_t text, uint64_t length) {
    if (length > WRITE_MAX || !user_buffer_ok(text, length)) return -1;
    const char *p = (const char *)text;
    for (uint64_t i = 0; i < length; i++) kprintf("%c", p[i]);
    return length;
}

void syscall_dispatch(struct interrupt_frame *frame) {
    int64_t result = -1;            /* -1: unknown call or bad arguments */
    switch (frame->rax) {
    case SYS_EXIT:
        kprintf("[kernel] thread %d exited with code %ld\n",
                thread_current()->id, (int64_t)frame->rdi);
        thread_exit();
    case SYS_WRITE:
        result = sys_write(frame->rdi, frame->rsi);
        break;
    case SYS_SLEEP:
        thread_sleep(frame->rdi);
        result = 0;
        break;
    case SYS_GETPID:
        result = thread_current()->id;
        break;
    case SYS_UPTIME:
        result = timer_ticks() * 10;
        break;
    }
    frame->rax = result;            /* the stub's pops put this in the user's rax */
}
