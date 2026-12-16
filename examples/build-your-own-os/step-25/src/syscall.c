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

#define WRITE_MAX 4096              /* the most one write may print      */
#define IO_MAX    65536             /* the most one read or write may move */

/* A file a program has opened. Its number is its slot in thread->files. */
struct open_file {
    struct vfs_node node;
    uint64_t offset;                /* where the next read or write goes */
    int mode;                       /* OPEN_READ, OPEN_WRITE or OPEN_APPEND */
};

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

/* Copy a '\0'-terminated string from a program into `out`, checking each
   page before touching it. False if it is not readable or too long. */
static bool copy_string_from_user(char *out, uint64_t address, size_t size) {
    for (size_t i = 0; i < size; i++) {
        uint64_t at = address + i;
        if ((i == 0 || (at & 0xFFF) == 0) && !user_buffer_ok(at, 1, false)) return false;
        out[i] = *(const char *)at;
        if (out[i] == '\0') return true;
    }
    return false;
}

/* The open file with number `fd`, or NULL if there is none. */
static struct open_file *get_file(uint64_t fd) {
    if (fd >= MAX_FILES) return NULL;
    return thread_current()->files[fd];
}

static int64_t sys_write(uint64_t text, uint64_t length) {
    if (length > WRITE_MAX || !user_buffer_ok(text, length, false)) return -1;
    const char *p = (const char *)text;
    for (uint64_t i = 0; i < length; i++) kprintf("%c", p[i]);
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
    /* The program's address space is loaded, so the driver can copy
       straight into its buffer. */
    int64_t n = vfs_read(&f->node, f->offset, (void *)buffer, length);
    if (n > 0) f->offset += n;
    return n;
}

static int64_t sys_write_file(uint64_t fd, uint64_t data, uint64_t length) {
    struct open_file *f = get_file(fd);
    if (f == NULL || f->mode == OPEN_READ) return -1;
    if (length > IO_MAX) length = IO_MAX;
    if (!user_buffer_ok(data, length, false)) return -1;
    int64_t n = vfs_write(&f->node, f->offset, (const void *)data, length);
    if (n > 0) f->offset += n;
    return n;
}

static int64_t sys_close(uint64_t fd) {
    struct open_file *f = get_file(fd);
    if (f == NULL) return -1;
    kfree(f);
    thread_current()->files[fd] = NULL;
    return 0;
}

static int64_t sys_args(uint64_t buffer, uint64_t size) {
    const char *args = thread_current()->args;
    uint64_t length = strlen(args);
    if (size == 0 || length + 1 > size || !user_buffer_ok(buffer, length + 1, true)) return -1;
    memcpy((void *)buffer, args, length + 1);
    return length;
}

void syscall_dispatch(struct interrupt_frame *frame) {
    int64_t result = -1;            /* -1: unknown call or bad arguments */
    switch (frame->rax) {
    case SYS_EXIT:
        kprintf("[kernel] thread %d exited with code %ld\n",
                thread_current()->id, (int64_t)frame->rdi);
        thread_exit();              /* the idle thread frees any files left open */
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
    }
    frame->rax = result;            /* the stub's pops put this in the user's rax */
}
