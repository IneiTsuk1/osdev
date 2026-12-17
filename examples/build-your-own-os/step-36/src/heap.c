#include <stdint.h>
#include <stdbool.h>
#include "heap.h"
#include "memory.h"
#include "pmm.h"
#include "vmm.h"
#include "print.h"
#include "lock.h"

/* Threads share the heap: only one may change the block list at a time. */
static struct lock heap_lock;

/* The heap lives at its own virtual address, far from everything else,
   and grows upwards one page at a time. */
#define HEAP_START 0xffffc00000000000ull
#define HEAP_MAX   (64ull * 1024 * 1024)     /* stop at 64 MiB */

/* Every block, used or free, starts with this header. */
struct block {
    size_t size;            /* bytes available after the header */
    bool free;
    struct block *next;     /* the block that follows in memory  */
};

#define HEADER_SIZE ((sizeof(struct block) + 15) & ~(size_t)15)  /* 32 bytes */
#define MIN_SPLIT   (HEADER_SIZE + 16)   /* don't make free blocks smaller than this */

static struct block *first;      /* the lowest block */
static uint64_t heap_end;        /* end of the mapped heap area */

/* Map one more page at the end of the heap. Returns false if out of memory. */
static bool grow_one_page(void) {
    if (heap_end + PAGE_SIZE > HEAP_START + HEAP_MAX) return false;
    uint64_t frame = pmm_alloc();
    if (frame == 0) return false;
    vmm_map(heap_end, frame, PTE_WRITABLE | PTE_NO_EXECUTE);
    heap_end += PAGE_SIZE;
    return true;
}

void heap_init(void) {
    heap_end = HEAP_START;
    grow_one_page();
    first = (struct block *)HEAP_START;
    first->size = PAGE_SIZE - HEADER_SIZE;
    first->free = true;
    first->next = NULL;
    kprintf("Heap: starts at %p\n", (void *)HEAP_START);
}

/* If a free block is much bigger than needed, cut the rest off as a new free block. */
static void split(struct block *b, size_t size) {
    if (b->size >= size + MIN_SPLIT) {
        struct block *rest = (struct block *)((uint8_t *)b + HEADER_SIZE + size);
        rest->size = b->size - size - HEADER_SIZE;
        rest->free = true;
        rest->next = b->next;
        b->size = size;
        b->next = rest;
    }
}

static void *kmalloc_unlocked(size_t size) {
    if (size == 0 || size > SIZE_MAX - 15) return NULL;   /* rounding up must not wrap */
    size = (size + 15) & ~(size_t)15;          /* keep every block 16-byte aligned */

    for (;;) {
        /* First fit: walk the blocks and take the first free one that is big enough. */
        struct block *last = NULL;
        for (struct block *b = first; b != NULL; b = b->next) {
            if (b->free && b->size >= size) {
                split(b, size);
                b->free = false;
                return (uint8_t *)b + HEADER_SIZE;
            }
            last = b;
        }

        /* Nothing fits: map another page and add it to the last block, or
           start a new block if the last one is in use. */
        uint64_t old_end = heap_end;
        if (!grow_one_page()) return NULL;
        if (last->free) {
            last->size += PAGE_SIZE;
        } else {
            struct block *b = (struct block *)old_end;
            b->size = PAGE_SIZE - HEADER_SIZE;
            b->free = true;
            b->next = NULL;
            last->next = b;
        }
    }
}

void *kmalloc(size_t size) {
    lock_acquire(&heap_lock);
    void *result = kmalloc_unlocked(size);
    lock_release(&heap_lock);
    return result;
}

void kfree(void *pointer) {
    if (pointer == NULL) return;
    lock_acquire(&heap_lock);
    struct block *b = (struct block *)((uint8_t *)pointer - HEADER_SIZE);
    b->free = true;

    /* Merge neighbouring free blocks so the heap does not break into crumbs. */
    for (struct block *x = first; x != NULL; x = x->next) {
        while (x->free && x->next != NULL && x->next->free) {
            x->size += HEADER_SIZE + x->next->size;
            x->next = x->next->next;
        }
    }
    lock_release(&heap_lock);
}
