#pragma once
#include <stdint.h>

/* Where user programs live in the address space. */
#define USER_CODE_START 0x0000000000400000ull   /* 4 MiB                    */
#define USER_STACK_TOP  0x00007FFFFFFFF000ull   /* near the top of the lower half */
#define USER_STACK_SIZE (16 * 1024)

/* Start a thread that runs the demo program in user mode. Returns its id, or -1. */
int user_run_demo(void);
