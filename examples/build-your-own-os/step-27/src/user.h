#pragma once
#include <stdint.h>
#include <stddef.h>

/* Where user programs live in the address space. */
#define USER_CODE_START 0x0000000000400000ull   /* 4 MiB                    */
#define USER_STACK_TOP  0x00007FFFFFFFF000ull   /* near the top of the lower half */
#define USER_STACK_SIZE (16 * 1024)
#define USER_SPACE_END  0x0000800000000000ull   /* the lower half ends here */

/* Load an ELF program and start a thread that runs it in user mode.
   `args` is the text the program can ask for with the args system call,
   and `cwd` the directory its relative paths start from.
   Returns the thread's id, or -1 if the program could not be loaded. */
int user_run_program(const char *name, const uint8_t *elf, size_t size, const char *args,
                     const char *cwd);
