#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Non-maskable interrupts (step 45). */

/* True if the CPUs have FSGSBASE and the kernel switched it on. */
extern bool fsgsbase_on;

/* On every CPU, after gdt_load and idt_load: switch FSGSBASE on if the
   CPU has it (CPUID leaf 7, EBX bit 0) and `use` is true. */
void fsgsbase_init_cpu(bool use);

/* Send an NMI to every other CPU and print where each one was. With
   `hang`, first make one CPU spin with interrupts off. */
void nmi_report_all(bool hang);
