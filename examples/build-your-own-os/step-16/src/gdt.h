#pragma once
#include <stdint.h>

/* Selectors: the byte offset of each entry in the GDT. */
#define KERNEL_CODE 0x08
#define KERNEL_DATA 0x10
#define USER_DATA   0x18
#define USER_CODE   0x20
#define TSS_SELECTOR 0x28

void gdt_init(void);

/* Give the TSS a stack for interrupt stack table slot `index` (1 to 7). */
void tss_set_ist(int index, uint64_t stack_top);

/* Set the stack the CPU switches to when an interrupt arrives in user mode. */
void tss_set_rsp0(uint64_t stack_top);
