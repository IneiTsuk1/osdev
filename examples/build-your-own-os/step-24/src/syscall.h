#pragma once
#include "idt.h"

/* System call numbers: a user program puts one in rax before int 0x80.
   Arguments go in rdi, rsi and rdx; the result comes back in rax.
   -1 means the call failed. */
#define SYS_EXIT        0   /* exit(code)                                */
#define SYS_WRITE       1   /* write(text, length): to the screen        */
#define SYS_SLEEP       2   /* sleep(milliseconds)                       */
#define SYS_GETPID      3   /* getpid() -> thread id                     */
#define SYS_UPTIME      4   /* uptime() -> milliseconds                  */
#define SYS_OPEN        5   /* open(path, mode) -> file number           */
#define SYS_READ        6   /* read(file, buffer, length) -> bytes read  */
#define SYS_WRITE_FILE  7   /* write_file(file, data, length) -> bytes   */
#define SYS_CLOSE       8   /* close(file)                               */
#define SYS_ARGS        9   /* args(buffer, size) -> length              */

/* Modes for SYS_OPEN. */
#define OPEN_READ   0       /* read an existing file                     */
#define OPEN_WRITE  1       /* write from the start: make it, or empty it */
#define OPEN_APPEND 2       /* write at the end: make it if needed       */

/* Called by interrupt_dispatch for vector 0x80. */
void syscall_dispatch(struct interrupt_frame *frame);
