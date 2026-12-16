#include <stdbool.h>
#include "user.h"
#include "elf.h"
#include "thread.h"
#include "memory.h"
#include "pmm.h"
#include "vmm.h"
#include "string.h"
#include "print.h"

/* In usermode.asm. */
void enter_user_mode(uint64_t rip, uint64_t rsp);

static uint64_t program_entry;

/* Map `size` bytes of fresh, zeroed memory at `virt` for user mode. */
static bool map_user_memory(uint64_t virt, uint64_t size, uint64_t flags) {
    for (uint64_t offset = 0; offset < size; offset += PAGE_SIZE) {
        uint64_t frame = pmm_alloc();
        if (frame == 0) return false;
        memset(phys_to_virt(frame), 0, PAGE_SIZE);
        vmm_map(virt + offset, frame, flags | PTE_USER);
    }
    return true;
}

/* The new thread starts here, in the kernel, then leaves for user mode. */
static void user_thread_entry(void *arg) {
    (void)arg;
    enter_user_mode(program_entry, USER_STACK_TOP);
}

int user_run_program(const char *name, const uint8_t *elf, size_t size) {
    /* All programs share one user half for now, so first throw away
       whatever the last program left there. */
    vmm_clear_user_space();

    if (!elf_load(elf, size, &program_entry)) return -1;
    if (!map_user_memory(USER_STACK_TOP - USER_STACK_SIZE, USER_STACK_SIZE,
                         PTE_WRITABLE | PTE_NO_EXECUTE)) return -1;

    struct thread *t = thread_create(name, user_thread_entry, NULL);
    return t ? t->id : -1;
}
