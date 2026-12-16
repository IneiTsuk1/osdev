#pragma once
#include <stddef.h>

void heap_init(void);

/* Allocate `size` bytes. Returns NULL if memory runs out. */
void *kmalloc(size_t size);

/* Give back memory from kmalloc. kfree(NULL) does nothing. */
void kfree(void *pointer);
