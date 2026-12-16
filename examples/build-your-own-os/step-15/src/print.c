#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include "print.h"
#include "serial.h"
#include "console.h"
#include "lock.h"

/* One kprintf at a time, so lines from different threads do not mix. */
static struct lock print_lock;

/* Every character the kernel prints goes through here. */
static void put_char(char c) {
    serial_putc(c);
    console_putc(c);
}

static void put_string(const char *s) {
    while (*s) put_char(*s++);
}

/* Print a number in base 10 or 16, padded to `width` with `pad`. */
static void put_number(uint64_t value, int base, bool negative, int width, char pad) {
    char digits[24];
    int count = 0;
    do {
        digits[count++] = "0123456789abcdef"[value % base];
        value /= base;
    } while (value != 0);
    if (negative) digits[count++] = '-';
    while (count < width) {
        put_char(pad);
        width--;
    }
    while (count > 0) put_char(digits[--count]);
}

void kprintf(const char *format, ...) {
    va_list args;
    va_start(args, format);
    lock_acquire(&print_lock);

    for (const char *p = format; *p != '\0'; p++) {
        if (*p != '%') {
            put_char(*p);
            continue;
        }
        p++;                                   /* skip the '%' */

        char pad = ' ';
        if (*p == '0') { pad = '0'; p++; }
        int width = 0;
        while (*p >= '0' && *p <= '9') width = width * 10 + (*p++ - '0');
        bool is_long = false;
        if (*p == 'l') { is_long = true; p++; }

        switch (*p) {
        case 's': {
            const char *s = va_arg(args, const char *);
            put_string(s ? s : "(null)");
            break;
        }
        case 'c':
            put_char((char)va_arg(args, int));
            break;
        case 'd': {
            int64_t v = is_long ? va_arg(args, int64_t) : va_arg(args, int);
            uint64_t magnitude = v < 0 ? -(uint64_t)v : (uint64_t)v;
            put_number(magnitude, 10, v < 0, width, pad);
            break;
        }
        case 'u':
            put_number(is_long ? va_arg(args, uint64_t) : va_arg(args, unsigned), 10, false, width, pad);
            break;
        case 'x':
            put_number(is_long ? va_arg(args, uint64_t) : va_arg(args, unsigned), 16, false, width, pad);
            break;
        case 'p':
            put_string("0x");
            put_number((uint64_t)va_arg(args, void *), 16, false, 16, '0');
            break;
        case '%':
            put_char('%');
            break;
        case '\0':                             /* format ended after '%' */
            p--;
            break;
        default:                               /* unknown: print it as-is */
            put_char('%');
            put_char(*p);
            break;
        }
    }

    lock_release(&print_lock);
    va_end(args);
}
