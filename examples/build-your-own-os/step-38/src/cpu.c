#include <stddef.h>
#include "cpu.h"
#include "limine.h"
#include "print.h"
#include "heap.h"
#include "vmm.h"
#include "idt.h"
#include "timer.h"

struct cpu cpus[MAX_CPUS];
int cpu_count;

/* smp.asm loads cpu->stack_top from offset 8. */
_Static_assert(offsetof(struct cpu, stack_top) == 8, "smp.asm expects stack_top at offset 8");

/* Ask Limine to start the other CPUs and park them, waiting for us. */
__attribute__((used, section(".limine_requests")))
static volatile struct limine_mp_request mp_request = {
    .id = LIMINE_MP_REQUEST_ID,
    .revision = 0,
    .flags = 0,                 /* xAPIC mode: no x2APIC */
};

/* The kernel's page tables, for smp.asm: an AP starts on Limine's. */
uint64_t kernel_cr3;

/* In smp.asm. */
void ap_entry(struct limine_mp_info *info);

/* The local APIC ID of the CPU running this, from the CPUID instruction
   (leaf 1, bits 24-31 of EBX). */
static uint32_t lapic_id_now(void) {
    uint32_t eax, ebx, ecx, edx;
    __asm__ volatile ("cpuid" : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx) : "a"(1), "c"(0));
    return ebx >> 24;
}

void cpu_init_bsp(void) {
    struct cpu *c = &cpus[0];
    c->self = c;
    c->index = 0;
    c->lapic_id = lapic_id_now();
    c->online = true;
    cpu_count = 1;
}

struct cpu *cpu_current(void) {
    /* Look ourselves up by APIC ID. Simple, but CPUID is slow (and in a
       virtual machine it traps to the hypervisor): step 39 replaces this. */
    uint32_t id = lapic_id_now();
    for (int i = 0; i < cpu_count; i++) {
        if (cpus[i].lapic_id == id) return &cpus[i];
    }
    return &cpus[0];
}

/* Where an AP arrives, on its own stack and our page tables (smp.asm). */
void ap_main(struct cpu *c) {
    gdt_load(c);
    idt_load();
    __atomic_store_n(&c->online, true, __ATOMIC_RELEASE);
    kprintf("CPU %d: online, local APIC ID %u\n", c->index, c->lapic_id);
    /* Nothing to do yet: sleep, with interrupts off, for good. */
    for (;;) __asm__ volatile ("cli; hlt");
}

static int cpus_online(void) {
    int n = 0;
    for (int i = 0; i < cpu_count; i++) {
        if (__atomic_load_n(&cpus[i].online, __ATOMIC_ACQUIRE)) n++;
    }
    return n;
}

void smp_init(void) {
    struct limine_mp_response *r = mp_request.response;
    if (r == NULL) {
        kprintf("SMP: the bootloader started no other CPUs.\n");
        return;
    }
    kprintf("SMP: %lu CPUs, the BSP has local APIC ID %u\n", r->cpu_count, r->bsp_lapic_id);
    kernel_cr3 = vmm_kernel_space();

    for (uint64_t i = 0; i < r->cpu_count; i++) {
        struct limine_mp_info *info = r->cpus[i];
        if (info->lapic_id == r->bsp_lapic_id) continue;      /* that is us */
        if (cpu_count == MAX_CPUS) break;
        void *stack = kmalloc(CPU_STACK_SIZE);
        if (stack == NULL) break;

        struct cpu *c = &cpus[cpu_count];
        c->self = c;
        c->index = cpu_count;
        c->lapic_id = info->lapic_id;
        c->stack_top = (uint64_t)stack + CPU_STACK_SIZE;
        cpu_count++;

        /* Everything the AP needs must be written before it is released:
           the "release" store makes sure it sees all of it. */
        info->extra_argument = (uint64_t)c;
        __atomic_store_n((uint64_t *)&info->goto_address, (uint64_t)ap_entry, __ATOMIC_RELEASE);
    }

    /* Wait up to a second for them all to say hello. */
    uint64_t give_up = timer_ticks() + 100;
    while (cpus_online() < cpu_count && timer_ticks() < give_up) {
        __asm__ volatile ("hlt");
    }
    kprintf("SMP: %d of %d CPUs online\n", cpus_online(), cpu_count);
}

void cpu_list(void) {
    for (int i = 0; i < cpu_count; i++) {
        kprintf("  CPU %d  APIC ID %2u  %s  %s\n", i, cpus[i].lapic_id,
                i == 0 ? "BSP" : "AP ", cpus[i].online ? "online" : "did not start");
    }
}
