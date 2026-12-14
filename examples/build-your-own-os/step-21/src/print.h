#pragma once

/* A small printf for the kernel. Supports %s %c %d %u %x %p %%,
   the "l" size prefix (%ld, %lu, %lx), and a width such as %016lx. */
void kprintf(const char *format, ...);
