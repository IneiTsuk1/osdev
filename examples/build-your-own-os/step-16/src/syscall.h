#pragma once
#include "idt.h"

/* System call numbers: a user program puts one in rax before int 0x80.
   Arguments go in rdi, rsi and rdx; the result comes back in rax. */
#define SYS_EXIT    0   /* exit(code)                 */
#define SYS_WRITE   1   /* write(text, length)        */
#define SYS_SLEEP   2   /* sleep(milliseconds)        */
#define SYS_GETPID  3   /* getpid() -> thread id      */
#define SYS_UPTIME  4   /* uptime() -> milliseconds   */

/* Called by interrupt_dispatch for vector 0x80. */
void syscall_dispatch(struct interrupt_frame *frame);
