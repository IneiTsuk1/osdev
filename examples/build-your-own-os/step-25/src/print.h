#pragma once
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>

/* A small printf for the kernel. Supports %s %c %d %u %x %p %%,
   the "l" size prefix (%ld, %lu, %lx), and a width such as %016lx. */
void kprintf(const char *format, ...);

/* The same, with the arguments already gathered by va_start. */
void kvprintf(const char *format, va_list args);

/* Text caught by print_capture_start, in memory from kmalloc. */
struct captured {
    char *data;                     /* '\0'-terminated; NULL if nothing yet */
    size_t length, capacity;
};

/* From now on, what the calling thread prints goes into `into` instead of
   the screen. Other threads still print to the screen. */
void print_capture_start(struct captured *into);
void print_capture_stop(void);
bool print_capturing(void);

/* Print to the screen even while capturing: for error messages, which
   should be seen rather than end up in a file. */
void kvprintf_screen(const char *format, va_list args);
