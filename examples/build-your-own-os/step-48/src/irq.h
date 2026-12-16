#pragma once
#include <stdint.h>
#include <stdbool.h>

/* A function that handles one hardware interrupt line (IRQ 0-15). */
typedef void (*irq_handler)(void);

/* Set up the interrupt controllers. All IRQs start masked (switched off). */
void irq_init(void);

/* Run `handler` whenever IRQ `irq` fires, and unmask that IRQ. */
void irq_register(uint8_t irq, irq_handler handler);

/* Called from interrupt_dispatch for vectors 32-47. */
void irq_dispatch(uint8_t irq);

/* Send IRQ `irq` to CPU number `cpu` from now on (I/O APIC only, step 44). */
bool irq_route(uint8_t irq, int cpu);

/* Print where each IRQ in use goes, and how often it came. */
void irq_list(void);
