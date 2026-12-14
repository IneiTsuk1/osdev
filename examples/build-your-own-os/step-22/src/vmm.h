#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "limine.h"

/* Bits in a page table entry. */
#define PTE_PRESENT    (1ull << 0)   /* the mapping exists               */
#define PTE_WRITABLE   (1ull << 1)   /* writes are allowed               */
#define PTE_USER       (1ull << 2)   /* user programs may use it         */
#define PTE_NO_CACHE   (1ull << 4)   /* for device memory                */
#define PTE_NO_EXECUTE (1ull << 63)  /* code may not run from it         */

void vmm_init(struct limine_memmap_response *memmap,
              struct limine_executable_address_response *kernel_address);

/* Map one 4 KiB page: virtual address virt -> physical address phys. */
void vmm_map(uint64_t virt, uint64_t phys, uint64_t flags);

/* The physical address that `virt` is mapped to, or 0 if it is not mapped. */
uint64_t vmm_translate(uint64_t virt);

/* Is `virt` on a page that user mode may access? */
bool vmm_is_user_page(uint64_t virt);

/* Unmap and free everything in the lower (user) half of the address space. */
void vmm_clear_user_space(void);

/* Remove the mapping for one page. */
void vmm_unmap(uint64_t virt);
