/* The system calls, wrapped as C functions for user programs.
   Each one puts the call number in rax and the arguments in rdi and rsi,
   runs int 0x80, and returns what the kernel left in rax. */
#pragma once
#include <stdint.h>

#define SYS_EXIT    0
#define SYS_WRITE   1
#define SYS_SLEEP   2
#define SYS_GETPID  3
#define SYS_UPTIME  4

static inline int64_t syscall2(uint64_t number, uint64_t arg1, uint64_t arg2) {
    int64_t result;
    __asm__ volatile ("int $0x80"
                      : "=a"(result)
                      : "a"(number), "D"(arg1), "S"(arg2)
                      : "memory");
    return result;
}

static inline __attribute__((noreturn)) void exit(int code) {
    syscall2(SYS_EXIT, code, 0);
    for (;;) { }                    /* never reached */
}

static inline int64_t write(const char *text, uint64_t length) {
    return syscall2(SYS_WRITE, (uint64_t)text, length);
}

static inline void sleep(uint64_t milliseconds) {
    syscall2(SYS_SLEEP, milliseconds, 0);
}

static inline int getpid(void) {
    return syscall2(SYS_GETPID, 0, 0);
}

static inline uint64_t uptime(void) {
    return syscall2(SYS_UPTIME, 0, 0);
}

/* Two helpers built on write: print a string, and print a number. */
static inline void print(const char *text) {
    uint64_t length = 0;
    while (text[length]) length++;
    write(text, length);
}

static inline void print_number(uint64_t value) {
    char digits[20];
    int count = 0;
    do {
        digits[19 - count++] = '0' + value % 10;
        value /= 10;
    } while (value);
    write(digits + 20 - count, count);
}

static inline void print_hex(uint64_t value) {
    char digits[18] = "0x";
    for (int i = 0; i < 16; i++) {
        digits[17 - i] = "0123456789abcdef"[value & 0xF];
        value >>= 4;
    }
    write(digits, 18);
}
