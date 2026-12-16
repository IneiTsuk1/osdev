#pragma once
#include <stdint.h>

/* After changing or removing kernel mappings for [start, end), make every
   CPU forget them: flush this CPU's TLB, then ask the others (step 38). */
void tlb_shootdown(uint64_t start, uint64_t end);

/* How many shootdowns have been sent. */
uint64_t tlb_shootdown_count(void);
