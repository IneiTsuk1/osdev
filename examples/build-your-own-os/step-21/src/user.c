#include <stdbool.h>
#include "user.h"
#include "thread.h"
#include "memory.h"
#include "pmm.h"
#include "vmm.h"
#include "string.h"
#include "print.h"

/* In user_demo.asm and usermode.asm. */
extern const uint8_t user_demo_start[], user_demo_end[];
void enter_user_mode(uint64_t rip, uint64_t rsp);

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
    enter_user_mode(USER_CODE_START, USER_STACK_TOP);
}

int user_run_demo(void) {
    static bool loaded;
    if (!loaded) {
        uint64_t size = user_demo_end - user_demo_start;
        /* Code: readable and runnable by user mode, not writable. */
        if (!map_user_memory(USER_CODE_START, size, 0)) return -1;
        /* That page is read-only, even for the kernel (Limine turns on
           CR0.WP), so copy the code in through the HHDM view of its frame. */
        uint64_t phys = vmm_translate(USER_CODE_START);
        memcpy(phys_to_virt(phys), user_demo_start, size);
        /* Stack: readable and writable, never runnable. */
        if (!map_user_memory(USER_STACK_TOP - USER_STACK_SIZE, USER_STACK_SIZE,
                             PTE_WRITABLE | PTE_NO_EXECUTE)) return -1;
        loaded = true;
    }
    struct thread *t = thread_create("user", user_thread_entry, NULL);
    return t ? t->id : -1;
}
