#include <stdint.h>
#include "gdt.h"

/* The task state segment. In 64-bit mode it only holds stack pointers. */
struct __attribute__((packed)) tss {
    uint32_t reserved0;
    uint64_t rsp[3];        /* stacks for entering ring 0, 1, 2 from user mode */
    uint64_t reserved1;
    uint64_t ist[7];        /* interrupt stack table: known-good stacks       */
    uint64_t reserved2;
    uint16_t reserved3;
    uint16_t iopb_offset;   /* no I/O permission map: point past the end     */
};
_Static_assert(sizeof(struct tss) == 104, "the TSS must be 104 bytes");

/* What lgdt needs: the table's size minus one, and its address. */
struct __attribute__((packed)) gdt_pointer {
    uint16_t limit;
    uint64_t base;
};

static uint64_t gdt[7];
static struct tss tss;

void gdt_init(void) {
    gdt[0] = 0;                        /* the CPU requires an empty first entry */
    gdt[1] = 0x00AF9A000000FFFF;       /* 0x08 kernel code: ring 0, 64-bit      */
    gdt[2] = 0x00CF92000000FFFF;       /* 0x10 kernel data: ring 0, writable    */
    gdt[3] = 0x00CFF2000000FFFF;       /* 0x18 user data:   ring 3, writable    */
    gdt[4] = 0x00AFFA000000FFFF;       /* 0x20 user code:   ring 3, 64-bit      */

    /* The TSS descriptor is 16 bytes, so it fills entries 5 and 6. */
    uint64_t base = (uint64_t)&tss;
    uint64_t limit = sizeof(tss) - 1;
    tss.iopb_offset = sizeof(tss);
    gdt[5] = (limit & 0xFFFF)
           | ((base & 0xFFFFFF) << 16)
           | (0x89ull << 40)                    /* present, type 9: 64-bit TSS */
           | (((limit >> 16) & 0xF) << 48)
           | (((base >> 24) & 0xFF) << 56);
    gdt[6] = base >> 32;

    struct gdt_pointer pointer = { sizeof(gdt) - 1, (uint64_t)gdt };

    __asm__ volatile (
        "lgdt %0\n\t"
        /* Point the data segment registers at the kernel data entry. */
        "mov $0x10, %%ax\n\t"
        "mov %%ax, %%ds\n\t"
        "mov %%ax, %%es\n\t"
        "mov %%ax, %%ss\n\t"
        "xor %%ax, %%ax\n\t"
        "mov %%ax, %%fs\n\t"
        "mov %%ax, %%gs\n\t"
        /* CS can't be set with mov: push the new CS and a return
           address, then "return" to the very next line. */
        "pushq $0x08\n\t"
        "lea 1f(%%rip), %%rax\n\t"
        "pushq %%rax\n\t"
        "lretq\n"
        "1:\n\t"
        /* Tell the CPU where the TSS is. */
        "mov $0x28, %%ax\n\t"
        "ltr %%ax\n\t"
        : : "m"(pointer) : "rax", "memory");
}

void tss_set_ist(int index, uint64_t stack_top) {
    tss.ist[index - 1] = stack_top;
}

void tss_set_rsp0(uint64_t stack_top) {
    tss.rsp[0] = stack_top;
}
