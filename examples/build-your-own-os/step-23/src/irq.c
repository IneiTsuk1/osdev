#include "irq.h"
#include "io.h"
#include "memory.h"
#include "vmm.h"
#include "print.h"

/* The two 8259 PICs: a "master" for IRQ 0-7 and a "slave" for IRQ 8-15,
   chained to the master's IRQ 2. Each has a command and a data port. */
#define PIC1_COMMAND 0x20
#define PIC1_DATA    0x21
#define PIC2_COMMAND 0xA0
#define PIC2_DATA    0xA1
#define PIC_EOI      0x20    /* "end of interrupt" command */
#define PIC_READ_ISR 0x0B    /* ask which IRQ is being serviced */

#define IRQ_BASE_VECTOR 32   /* IRQ 0 becomes vector 32, IRQ 15 vector 47 */

static irq_handler handlers[16];

/* Old hardware needs a moment between PIC commands; writing to port 0x80
   (an unused port) is the traditional way to wait a little. */
static void io_wait(void) {
    outb(0x80, 0);
}

static void pic_remap(void) {
    /* ICW1: start the setup sequence; an ICW4 will follow. */
    outb(PIC1_COMMAND, 0x11); io_wait();
    outb(PIC2_COMMAND, 0x11); io_wait();
    /* ICW2: the first vector each PIC uses. */
    outb(PIC1_DATA, IRQ_BASE_VECTOR);     io_wait();
    outb(PIC2_DATA, IRQ_BASE_VECTOR + 8); io_wait();
    /* ICW3: the slave is connected to the master's IRQ 2. */
    outb(PIC1_DATA, 0x04); io_wait();     /* master: "slave on line 2" (bit 2) */
    outb(PIC2_DATA, 0x02); io_wait();     /* slave: "my number is 2"          */
    /* ICW4: 8086 mode. */
    outb(PIC1_DATA, 0x01); io_wait();
    outb(PIC2_DATA, 0x01); io_wait();
    /* Mask every IRQ except line 2, which the slave needs to reach the CPU. */
    outb(PIC1_DATA, 0xFB);
    outb(PIC2_DATA, 0xFF);
}

static uint64_t read_msr(uint32_t msr) {
    uint32_t low, high;
    __asm__ volatile ("rdmsr" : "=a"(low), "=d"(high) : "c"(msr));
    return ((uint64_t)high << 32) | low;
}

/* Limine switches on the CPU's local APIC and masks its LINT0 input, which is
   where the PIC is wired on PCs. Set LINT0 to "ExtINT" so PIC interrupts get through. */
static void lapic_pass_through_pic(void) {
    uint64_t lapic_phys = read_msr(0x1B) & 0xFFFFF000;   /* IA32_APIC_BASE */
    uint64_t lapic_virt = lapic_phys + hhdm_offset;
    vmm_map(lapic_virt, lapic_phys, PTE_WRITABLE | PTE_NO_CACHE | PTE_NO_EXECUTE);

    volatile uint32_t *lint0 = (volatile uint32_t *)(lapic_virt + 0x350);
    *lint0 = 0x700;   /* delivery mode ExtINT (bits 8-10 = 111), not masked */
}

void irq_init(void) {
    pic_remap();
    lapic_pass_through_pic();
}

void irq_register(uint8_t irq, irq_handler handler) {
    handlers[irq] = handler;
    if (irq < 8) {
        outb(PIC1_DATA, inb(PIC1_DATA) & ~(1 << irq));
    } else {
        outb(PIC2_DATA, inb(PIC2_DATA) & ~(1 << (irq - 8)));
    }
}

/* Is the PIC really servicing this IRQ? (bit set in its In-Service Register) */
static int in_service(uint16_t command_port, uint8_t line) {
    outb(command_port, PIC_READ_ISR);
    return inb(command_port) & (1 << line);
}

void irq_dispatch(uint8_t irq) {
    /* IRQ 7 and 15 can be "spurious": electrical noise that the PIC reports
       but did not really raise. Ignore them, and don't send an EOI for them
       (except to the master for a spurious 15, which it did see on line 2). */
    if (irq == 7 && !in_service(PIC1_COMMAND, 7)) return;
    if (irq == 15 && !in_service(PIC2_COMMAND, 7)) {
        outb(PIC1_COMMAND, PIC_EOI);
        return;
    }

    if (handlers[irq]) handlers[irq]();

    /* Tell the PIC(s) we are done, so they can send the next interrupt. */
    if (irq >= 8) outb(PIC2_COMMAND, PIC_EOI);
    outb(PIC1_COMMAND, PIC_EOI);
}
