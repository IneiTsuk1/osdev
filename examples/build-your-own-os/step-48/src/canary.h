#pragma once
#include <stdint.h>

/* Stack canaries (step 48). The compiler (-fstack-protector-strong) puts
   a secret value, the canary, between a function's local arrays and its
   saved return address, and checks it before the function returns. A
   buffer overflow that reaches the return address must write over the
   canary first, so the check catches it and calls __stack_chk_fail. */

/* Pick a random canary. Call it first thing in kmain, before any other
   function with a canary is running, and before the other CPUs start.
   Returns where the random value came from, to print later: it runs too
   early to print anything itself. */
const char *canary_init(void);
