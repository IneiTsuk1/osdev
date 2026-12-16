#include <stdbool.h>
#include "user.h"
#include "elf.h"
#include "thread.h"
#include "memory.h"
#include "pmm.h"
#include "vmm.h"
#include "string.h"
#include "print.h"
#include "lock.h"
#include "heap.h"
#include "syscall.h"

/* In usermode.asm. */
void enter_user_mode(uint64_t rip, uint64_t rsp);

/* Map `size` bytes of fresh, zeroed memory at `virt` for user mode. */
static bool map_user_memory(uint64_t space, uint64_t virt, uint64_t size, uint64_t flags) {
    for (uint64_t offset = 0; offset < size; offset += PAGE_SIZE) {
        uint64_t frame = pmm_alloc();
        if (frame == 0) return false;
        memset(phys_to_virt(frame), 0, PAGE_SIZE);
        vmm_map_user(space, virt + offset, frame, flags | PTE_USER);
    }
    return true;
}

/* The new thread starts here, in the kernel, then leaves for user mode. */
static void user_thread_entry(void *arg) {
    uint64_t entry = (uint64_t)arg;      /* each program has its own entry point */
    enter_user_mode(entry, USER_STACK_TOP);
}

int user_run_program(const char *name, const uint8_t *elf, size_t size, const char *args,
                     const char *cwd, const struct program_io *io) {
    /* The program gets its own copy of the piped input: the shell frees
       its copy as soon as the program has started. */
    char *input = NULL;
    if (io->input) {
        input = kmalloc(io->input_length + 1);
        if (input == NULL) return -1;
        memcpy(input, io->input, io->input_length);
    }
    /* Every program gets an address space of its own. */
    uint64_t space = vmm_create_address_space();
    if (space == 0) {
        kfree(input);
        return -1;
    }

    uint64_t entry;
    if (!elf_load(space, elf, size, &entry) ||
        !map_user_memory(space, USER_STACK_TOP - USER_STACK_SIZE, USER_STACK_SIZE,
                         PTE_WRITABLE | PTE_NO_EXECUTE)) {
        kfree(input);
        vmm_free_address_space(space);
        return -1;
    }

    /* Interrupts off, so the new thread cannot run before it knows its
       address space. */
    uint64_t flags = interrupts_off();
    struct thread *t = thread_create(name, user_thread_entry, (void *)entry);
    if (t) {
        t->address_space = space;
        size_t length = strlen(args);
        if (length > ARGS_MAX - 1) length = ARGS_MAX - 1;
        memcpy(t->args, args, length);          /* thread_create zeroed the rest */
        length = strlen(cwd);
        if (length > PATH_MAX - 1) length = PATH_MAX - 1;
        memcpy(t->cwd, cwd, length);
        length = strlen(io->env);
        if (length > ENV_MAX - 1) length = ENV_MAX - 1;
        memcpy(t->env, io->env, length);
        t->prints_for = io->prints_for;
        t->input = input;
        t->input_length = io->input_length;
        t->keyboard_input = io->keyboard && input == NULL;
        t->exit_code = io->exit_code;
        if (!syscall_open_standard(t)) t->state = THREAD_DEAD;   /* out of memory */
    }
    interrupts_restore(flags);
    if (t == NULL) {
        kfree(input);
        vmm_free_address_space(space);
        return -1;
    }
    return t->id;
}
