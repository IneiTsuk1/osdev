#include <stdbool.h>
#include "syscall.h"
#include "thread.h"
#include "timer.h"
#include "vmm.h"
#include "user.h"
#include "vfs.h"
#include "heap.h"
#include "string.h"
#include "print.h"
#include "path.h"
#include "line.h"
#include "protect.h"
#include "pmm.h"
#include "memory.h"
#include "tlb.h"

#define WRITE_MAX 4096              /* the most one write may print      */
#define IO_MAX    65536             /* the most one read or write may move */

/* What a file descriptor stands for. */
enum file_kind {
    FILE_DISK,                      /* a file on a disk, from open      */
    FILE_INPUT,                     /* standard input: a pipe or keys   */
    FILE_OUTPUT,                    /* standard output                  */
    FILE_ERRORS,                    /* standard error                   */
};

/* A file a program has opened. Its number is its slot in thread->files. */
struct open_file {
    enum file_kind kind;
    struct vfs_node node;           /* FILE_DISK only                    */
    uint64_t offset;                /* where the next read or write goes */
    int mode;                       /* OPEN_READ, OPEN_WRITE or OPEN_APPEND */
};

bool syscall_open_standard(struct thread *t) {
    static const enum file_kind kinds[3] = { FILE_INPUT, FILE_OUTPUT, FILE_ERRORS };
    for (int fd = 0; fd < 3; fd++) {
        struct open_file *f = kmalloc(sizeof(*f));
        if (f == NULL) return false;             /* the reaper frees the others */
        memset(f, 0, sizeof(*f));
        f->kind = kinds[fd];
        f->mode = fd == STDIN ? OPEN_READ : OPEN_WRITE;
        t->files[fd] = f;
    }
    return true;
}

/* Is every byte from `address` to `address + length` user memory?
   Never trust a pointer from a user program: it could point into the
   kernel, or at nothing at all. With `writable`, the kernel is about to
   write there, so the pages must be writable too. */
static bool user_buffer_ok(uint64_t address, uint64_t length, bool writable) {
    if (address + length < address) return false;            /* wraps around */
    if (address + length > USER_SPACE_END) return false;     /* kernel half  */
    for (uint64_t page = address & ~0xFFFull; page < address + length; page += 0x1000) {
        if (!vmm_is_user_page(page, writable)) return false;
    }
    return true;
}

/* The only ways the kernel touches user memory (step 46). Each checks the
   pointer, then opens the SMAP window just for the copy. Anywhere else, a
   kernel bug that follows a user pointer faults at once. */
static bool copy_from_user(void *to, uint64_t from, uint64_t length) {
    if (!user_buffer_ok(from, length, false)) return false;
    user_access_begin();
    memcpy(to, (const void *)from, length);
    user_access_end();
    return true;
}

static bool copy_to_user(uint64_t to, const void *from, uint64_t length) {
    if (!user_buffer_ok(to, length, true)) return false;
    user_access_begin();
    memcpy((void *)to, from, length);
    user_access_end();
    return true;
}

/* Copy a '\0'-terminated string from a program into `out`, checking each
   page before touching it. False if it is not readable or too long. */
static bool copy_string_from_user(char *out, uint64_t address, size_t size) {
    for (size_t i = 0; i < size; i++) {
        uint64_t at = address + i;
        if ((i == 0 || (at & 0xFFF) == 0) && !user_buffer_ok(at, 1, false)) return false;
        user_access_begin();
        out[i] = *(const char *)at;
        user_access_end();
        if (out[i] == '\0') return true;
    }
    return false;
}

/* A kernel copy of `length` bytes of user memory, from kmalloc, or NULL
   if the pointer is bad or memory ran out. kfree it when done. */
static void *copy_in(uint64_t address, uint64_t length) {
    void *copy = kmalloc(length ? length : 1);
    if (copy != NULL && !copy_from_user(copy, address, length)) {
        kfree(copy);
        copy = NULL;
    }
    return copy;
}

/* The open file with number `fd`, or NULL if there is none. */
static struct open_file *get_file(uint64_t fd) {
    if (fd >= MAX_FILES) return NULL;
    return thread_current()->files[fd];
}

/* The old print call: the same as writing to standard output. */
static int64_t sys_write(uint64_t text, uint64_t length) {
    if (length > WRITE_MAX) return -1;
    char *copy = copy_in(text, length);
    if (copy == NULL) return -1;
    print_bytes(copy, length, false);
    kfree(copy);
    return length;
}

/* Lines typed for a program's standard input, and how far it has read. */
static char typed[LINE_MAX + 1];
static size_t typed_length, typed_offset;

/* End the running program with `code`, telling whoever waits for it. */
static __attribute__((noreturn)) void exit_program(int64_t code) {
    struct thread *t = thread_current();
    if (t->exit_code) *t->exit_code = code;
    if (t->prints_for == NULL) {                 /* started with "start": say so */
        kprintf("[kernel] thread %d exited with code %ld\n", t->id, code);
    }
    thread_exit();                               /* the idle thread frees its files */
}

/* Read standard input: from the pipe, or a line at a time from the
   keyboard, or nothing at all for a program running in the background. */
static int64_t read_input(char *buffer, uint64_t length) {
    struct thread *t = thread_current();
    if (t->input) {
        uint64_t left = t->input_length - t->input_offset;
        if (length > left) length = left;
        memcpy(buffer, t->input + t->input_offset, length);
        t->input_offset += length;
        return length;                           /* 0 at the end: end of file */
    }
    if (!t->keyboard_input) return 0;
    if (typed_offset == typed_length) {          /* nothing left: read a line */
        char line[LINE_MAX];
        t->reading_keyboard = true;
        enum line_result result = line_read("", line, NULL);
        t->reading_keyboard = false;
        if (result == LINE_CANCELLED) exit_program(130);   /* Ctrl+C */
        if (result == LINE_END) return 0;                   /* Ctrl+D */
        typed_length = strlen(line);
        memcpy(typed, line, typed_length);
        typed[typed_length++] = '\n';
        typed_offset = 0;
    }
    uint64_t left = typed_length - typed_offset;
    if (length > left) length = left;
    memcpy(buffer, typed + typed_offset, length);
    typed_offset += length;
    return length;
}

static int64_t sys_open(uint64_t path_address, uint64_t mode) {
    char given[PATH_MAX], path[PATH_MAX];
    struct thread *t = thread_current();
    if (mode > OPEN_APPEND || !copy_string_from_user(given, path_address, sizeof(given)) ||
        !path_resolve(t->cwd, given, path)) {      /* relative to the program's cwd */
        return -1;
    }
    int fd = -1;
    for (int i = 0; i < MAX_FILES; i++) {
        if (t->files[i] == NULL) { fd = i; break; }
    }
    if (fd < 0) return -1;                                   /* too many open */

    struct open_file *f = kmalloc(sizeof(*f));
    if (f == NULL) return -1;
    f->kind = FILE_DISK;
    bool exists = vfs_find(path, &f->node);
    bool ok;
    if (mode == OPEN_READ) {
        ok = exists && !f->node.is_directory;
    } else if (!exists) {
        ok = vfs_create(path, false, &f->node);              /* make a new file */
    } else {
        ok = !f->node.is_directory &&
             (mode == OPEN_APPEND || vfs_truncate(&f->node));
    }
    if (!ok) {
        kfree(f);
        return -1;
    }
    f->mode = mode;
    f->offset = mode == OPEN_APPEND ? f->node.size : 0;
    t->files[fd] = f;
    return fd;
}

static int64_t sys_read(uint64_t fd, uint64_t buffer, uint64_t length) {
    struct open_file *f = get_file(fd);
    if (f == NULL || f->mode != OPEN_READ) return -1;
    if (length > IO_MAX) length = IO_MAX;
    if (!user_buffer_ok(buffer, length, true)) return -1;
    if (f->kind == FILE_INPUT) {
        /* On the stack, not kmalloc: Ctrl+C ends the program inside
           read_input, and a kmalloc'd buffer would never be freed. */
        char chunk[512];
        if (length > sizeof(chunk)) length = sizeof(chunk);   /* a short read is allowed */
        int64_t n = read_input(chunk, length);
        if (n > 0 && !copy_to_user(buffer, chunk, n)) return -1;
        return n;
    }
    /* Read into the kernel's own buffer, then copy it out: the disk driver
       must not write to user memory itself (SMAP would stop it). */
    void *data = kmalloc(length ? length : 1);
    if (data == NULL) return -1;
    int64_t n = vfs_read(&f->node, f->offset, data, length);
    if (n > 0 && !copy_to_user(buffer, data, n)) n = -1;
    kfree(data);
    if (n > 0) f->offset += n;
    return n;
}

static int64_t sys_write_file(uint64_t fd, uint64_t data, uint64_t length) {
    struct open_file *f = get_file(fd);
    if (f == NULL || f->mode == OPEN_READ) return -1;
    if (length > IO_MAX) length = IO_MAX;
    char *copy = copy_in(data, length);
    if (copy == NULL) return -1;
    int64_t n = length;
    if (f->kind == FILE_OUTPUT || f->kind == FILE_ERRORS) {
        print_bytes(copy, length, f->kind == FILE_ERRORS);
    } else {
        n = vfs_write(&f->node, f->offset, copy, length);
        if (n > 0) f->offset += n;
    }
    kfree(copy);
    return n;
}

static int64_t sys_close(uint64_t fd) {
    struct open_file *f = get_file(fd);
    if (f == NULL) return -1;
    kfree(f);
    thread_current()->files[fd] = NULL;
    return 0;
}

/* Copy the value of exported variable `name` into `buffer`, or with an
   empty name, all of them as "NAME=value" lines. */
static int64_t sys_getenv(uint64_t name_address, uint64_t buffer, uint64_t size) {
    char name[64];
    if (!copy_string_from_user(name, name_address, sizeof(name))) return -1;
    const char *env = thread_current()->env;
    const char *value = env;
    size_t length = strlen(env);
    if (name[0]) {
        size_t n = strlen(name);
        value = NULL;
        for (const char *line = env; *line; ) {  /* look for "NAME=" at a line start */
            if (strncmp(line, name, n) == 0 && line[n] == '=') {
                value = line + n + 1;
                break;
            }
            while (*line && *line != '\n') line++;
            if (*line) line++;
        }
        if (value == NULL) return -1;
        length = 0;
        while (value[length] && value[length] != '\n') length++;
    }
    if (size == 0 || length + 1 > size) return -1;
    if (!copy_to_user(buffer, value, length) || !copy_to_user(buffer + length, "", 1)) return -1;
    return length;
}

static int64_t sys_args(uint64_t buffer, uint64_t size) {
    const char *args = thread_current()->args;
    uint64_t length = strlen(args);
    if (size == 0 || length + 1 > size || !copy_to_user(buffer, args, length + 1)) return -1;
    return length;
}

/* Two deliberately buggy system calls, for the exploit demo (step 46).
   Real kernels get bugs like these by accident: a pointer the kernel
   trusts, that a program has made point into its own memory. */
static int64_t sys_buggy_peek(uint64_t address) {
    return *(volatile int64_t *)address;        /* bug: no copy_from_user */
}

static int64_t sys_buggy_call(uint64_t address) {
    int64_t (*function)(void) = (int64_t (*)(void))address;
    return function();                          /* bug: runs whatever it is given */
}

/* memory(pages): grow or shrink the program's heap (step 53). */
#define USER_HEAP_START 0x10000000ull       /* below the stack, above the code */
#define USER_HEAP_MAX   256                 /* pages: 1 MiB */

static int64_t sys_memory(uint64_t pages) {
    struct thread *t = thread_current();
    if (pages > USER_HEAP_MAX) return -1;
    while (t->heap_pages < pages) {                         /* grow */
        uint64_t frame = pmm_alloc();
        if (frame == 0) return -1;
        memset(phys_to_virt(frame), 0, PAGE_SIZE);          /* never leak old data */
        vmm_map_user(t->address_space, USER_HEAP_START + t->heap_pages * PAGE_SIZE, frame,
                     PTE_WRITABLE | PTE_USER | PTE_NO_EXECUTE);
        t->heap_pages++;
    }
    if (t->heap_pages > pages) {                            /* shrink */
        uint64_t frames[USER_HEAP_MAX];
        uint64_t count = 0;
        uint64_t start = USER_HEAP_START + pages * PAGE_SIZE;
        uint64_t end = USER_HEAP_START + t->heap_pages * PAGE_SIZE;
        for (uint64_t page = start; page < end; page += PAGE_SIZE) {
            uint64_t frame = vmm_unmap_user(t->address_space, page);
            if (frame) frames[count++] = frame;
        }
        /* One flush for all the pages, and only then reuse the frames:
           until it, a TLB could still reach them. */
        tlb_user_flush(t, start, end);
        for (uint64_t i = 0; i < count; i++) pmm_free(frames[i]);
        t->heap_pages = pages;
    }
    return USER_HEAP_START;
}

void syscall_dispatch(struct interrupt_frame *frame) {
    int64_t result = -1;            /* -1: unknown call or bad arguments */
    switch (frame->rax) {
    case SYS_EXIT:
        exit_program((int64_t)frame->rdi);
    case SYS_WRITE:
        result = sys_write(frame->rdi, frame->rsi);
        break;
    case SYS_SLEEP:
        thread_sleep(frame->rdi);
        result = 0;
        break;
    case SYS_GETPID:
        result = thread_current()->id;
        break;
    case SYS_UPTIME:
        result = timer_ticks() * 10;
        break;
    case SYS_OPEN:
        result = sys_open(frame->rdi, frame->rsi);
        break;
    case SYS_READ:
        result = sys_read(frame->rdi, frame->rsi, frame->rdx);
        break;
    case SYS_WRITE_FILE:
        result = sys_write_file(frame->rdi, frame->rsi, frame->rdx);
        break;
    case SYS_CLOSE:
        result = sys_close(frame->rdi);
        break;
    case SYS_ARGS:
        result = sys_args(frame->rdi, frame->rsi);
        break;
    case SYS_GETENV:
        result = sys_getenv(frame->rdi, frame->rsi, frame->rdx);
        break;
    case SYS_BUGGY_PEEK:
        result = sys_buggy_peek(frame->rdi);
        break;
    case SYS_BUGGY_CALL:
        result = sys_buggy_call(frame->rdi);
        break;
    case SYS_MEMORY:
        result = sys_memory(frame->rdi);
        break;
    }
    frame->rax = result;            /* the stub's pops put this in the user's rax */
}
