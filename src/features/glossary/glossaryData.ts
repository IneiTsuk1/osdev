export interface GlossaryTerm {
  /** Stable id, used in URLs (/glossary#id) and by the <Term> MDX component. */
  id: string
  term: string
  aliases?: string[]
  definition: string
  /** Slug of the lesson or reference page that explains it best. */
  learnMore?: string
}

/** Plain-language definitions. Keep each to one or two sentences. Sorted on render. */
export const glossary: GlossaryTerm[] = [
  { id: 'address', term: 'Address', definition: 'A number that identifies one byte of memory, like a house number on a very long street.', learnMore: 'memory-fundamentals' },
  { id: 'alu', term: 'Arithmetic logic unit', aliases: ['ALU'], definition: 'The part of the CPU that does arithmetic (add, subtract) and logic (AND, OR, compare).', learnMore: 'cpu-fundamentals' },
  { id: 'assembly', term: 'Assembly language', definition: 'A human-readable form of machine code, where each line usually becomes one CPU instruction.', learnMore: 'c-and-assembly-for-kernels' },
  { id: 'bios', term: 'BIOS', definition: 'The firmware of older PCs. It tests the hardware at power-on and loads the first sector of a bootable disk.', learnMore: 'boot-process' },
  { id: 'bootloader', term: 'Bootloader', definition: 'A small program that loads the kernel into memory, collects information about the machine and jumps to the kernel. GRUB and Limine are common examples.', learnMore: 'boot-process' },
  { id: 'bus', term: 'Bus', definition: 'A shared set of wires, plus rules for using them, that carries data between the CPU, memory and devices.', learnMore: 'computer-architecture' },
  { id: 'cache', term: 'Cache', definition: 'Small, very fast memory close to the CPU that keeps copies of recently used data so it does not have to wait for RAM.', learnMore: 'memory-fundamentals' },
  { id: 'control-unit', term: 'Control unit', definition: 'The part of the CPU that decodes each instruction and tells the other parts what to do.', learnMore: 'cpu-fundamentals' },
  { id: 'cross-compiler', term: 'Cross-compiler', definition: 'A compiler that runs on one system but produces code for a different target, such as a bare machine with no operating system.', learnMore: 'cross-compiler' },
  { id: 'device-driver', term: 'Device driver', aliases: ['driver'], definition: 'Kernel code that knows how to operate one kind of hardware and offers it to the rest of the system through a simple interface.', learnMore: 'kernel-introduction' },
  { id: 'dma', term: 'Direct memory access', aliases: ['DMA'], definition: 'A way for a device to copy data to or from RAM by itself, without the CPU moving every byte.', learnMore: 'computer-architecture' },
  { id: 'elf', term: 'ELF', definition: 'Executable and Linkable Format: the file format most hobby kernels and Unix-like programs are built in.', learnMore: 'loading-programs' },
  { id: 'endianness', term: 'Endianness', aliases: ['little-endian', 'big-endian'], definition: 'The order in which a multi-byte number is stored in memory. x86 is little-endian: the lowest byte comes first.', learnMore: 'memory-fundamentals' },
  { id: 'exception', term: 'Exception', definition: 'An interrupt raised by the CPU itself because an instruction went wrong, such as dividing by zero or touching an unmapped page.', learnMore: 'interrupts-and-exceptions' },
  { id: 'fetch-decode-execute', term: 'Fetch-decode-execute cycle', aliases: ['instruction cycle'], definition: 'The loop every CPU runs: read the next instruction from memory, work out what it means, then do it.', learnMore: 'cpu-fundamentals' },
  { id: 'firmware', term: 'Firmware', definition: 'Software stored on the motherboard that runs first when the machine powers on. BIOS and UEFI are firmware.', learnMore: 'boot-process' },
  { id: 'frame', term: 'Frame', aliases: ['page frame'], definition: 'A fixed-size block of physical memory, usually 4 KiB, that a page can be mapped onto.', learnMore: 'x86-64-paging' },
  { id: 'freestanding', term: 'Freestanding', definition: 'Code that does not rely on a standard library or an operating system underneath it. Kernels are freestanding.', learnMore: 'kernel-introduction' },
  { id: 'heap', term: 'Heap', definition: 'An area of memory from which pieces of any size are handed out and given back while a program runs.', learnMore: 'kernel-heap' },
  { id: 'instruction-pointer', term: 'Instruction pointer', aliases: ['program counter', 'PC', 'RIP'], definition: 'The register that holds the address of the next instruction to run. Called RIP on x86-64 and PC on ARM and RISC-V.', learnMore: 'cpu-fundamentals' },
  { id: 'interrupt', term: 'Interrupt', definition: 'A signal that makes the CPU pause what it is doing, run a handler, then carry on where it left off.', learnMore: 'computer-architecture' },
  { id: 'isa', term: 'Instruction set architecture', aliases: ['ISA'], definition: 'The list of instructions, registers and rules a family of CPUs understands. x86-64, ARM64 and RISC-V are ISAs.', learnMore: 'cpu-fundamentals' },
  { id: 'kernel', term: 'Kernel', definition: 'The core of the operating system. It runs with full control of the hardware and shares it out between programs.', learnMore: 'kernel-introduction' },
  { id: 'kernel-mode', term: 'Kernel mode', aliases: ['supervisor mode', 'ring 0'], definition: 'The privileged CPU mode the kernel runs in, where every instruction and all memory are allowed.', learnMore: 'cpu-fundamentals' },
  { id: 'linker-script', term: 'Linker script', definition: 'A file that tells the linker where each part of the program goes in memory. Kernels need one because nothing else decides it for them.', learnMore: 'linkers-and-linker-scripts' },
  { id: 'mmio', term: 'Memory-mapped I/O', aliases: ['MMIO'], definition: 'Controlling a device by reading and writing special addresses that lead to the device instead of to RAM.', learnMore: 'computer-architecture' },
  { id: 'memory-map', term: 'Memory map', definition: 'A list, provided by the firmware or bootloader, of which physical address ranges are usable RAM and which are reserved.', learnMore: 'boot-process' },
  { id: 'mmu', term: 'Memory management unit', aliases: ['MMU'], definition: 'Hardware in the CPU that translates virtual addresses to physical ones using page tables and enforces access rights.', learnMore: 'memory-fundamentals' },
  { id: 'multiboot', term: 'Multiboot', aliases: ['Multiboot2'], definition: 'An open standard for how a bootloader loads a kernel and passes it information. GRUB supports it.', learnMore: 'multiboot2' },
  { id: 'operating-system', term: 'Operating system', aliases: ['OS'], definition: 'The software that manages a computer’s hardware and lets many programs use it safely: the kernel plus the tools and libraries around it.', learnMore: 'getting-started' },
  { id: 'page', term: 'Page', definition: 'A fixed-size block of virtual memory, usually 4 KiB, that the MMU maps to a physical frame.', learnMore: 'x86-64-paging' },
  { id: 'page-fault', term: 'Page fault', definition: 'An exception raised when code touches a virtual address that is not mapped, or is mapped without the needed permission.', learnMore: 'interrupts-and-exceptions' },
  { id: 'page-table', term: 'Page table', definition: 'A table in memory that the MMU reads to translate virtual addresses into physical ones.', learnMore: 'x86-64-paging' },
  { id: 'paging', term: 'Paging', definition: 'Splitting memory into pages and translating each virtual page to a physical frame, so every program can have its own address space.', learnMore: 'x86-64-paging' },
  { id: 'physical-address', term: 'Physical address', definition: 'The real location of a byte in RAM or in a device, as seen on the memory bus.', learnMore: 'memory-fundamentals' },
  { id: 'port-io', term: 'Port I/O', definition: 'An x86-only way to talk to devices through a separate set of numbered ports, using the in and out instructions.', learnMore: 'computer-architecture' },
  { id: 'privilege-level', term: 'Privilege level', aliases: ['ring', 'exception level'], definition: 'How much the CPU lets running code do. x86 calls them rings, ARM64 exception levels, RISC-V modes.', learnMore: 'cpu-fundamentals' },
  { id: 'process', term: 'Process', definition: 'A running program together with its own memory, open files and other resources.', learnMore: 'processes-and-threads' },
  { id: 'qemu', term: 'QEMU', definition: 'A free machine emulator. It runs your OS in a window, so a crash costs seconds instead of a reboot.', learnMore: 'emulators-and-debugging' },
  { id: 'ram', term: 'RAM', definition: 'The computer’s main working memory. Fast, large, and emptied when the power goes off.', learnMore: 'memory-fundamentals' },
  { id: 'register', term: 'Register', definition: 'A tiny storage slot inside the CPU that holds one value the CPU is working on right now.', learnMore: 'cpu-fundamentals' },
  { id: 'scheduler', term: 'Scheduler', definition: 'The part of the kernel that decides which task runs next and for how long.', learnMore: 'scheduling' },
  { id: 'stack', term: 'Stack', definition: 'An area of memory used last-in, first-out for function calls: return addresses, saved registers and local variables.', learnMore: 'memory-fundamentals' },
  { id: 'system-call', term: 'System call', aliases: ['syscall'], definition: 'The controlled way a program asks the kernel to do something it is not allowed to do itself, such as reading a file.', learnMore: 'user-mode-and-system-calls' },
  { id: 'tlb', term: 'Translation lookaside buffer', aliases: ['TLB'], definition: 'A cache inside the CPU of recent virtual-to-physical translations, so the page tables need not be walked every time.', learnMore: 'x86-64-paging' },
  { id: 'uefi', term: 'UEFI', definition: 'Modern PC firmware that replaced the BIOS. It loads boot programs from a FAT-formatted EFI system partition.', learnMore: 'boot-process' },
  { id: 'user-mode', term: 'User mode', aliases: ['ring 3'], definition: 'The restricted CPU mode ordinary programs run in. They must ask the kernel for anything that touches hardware or other programs.', learnMore: 'user-mode-and-system-calls' },
  { id: 'virtual-address', term: 'Virtual address', definition: 'An address as a program sees it. The MMU translates it to a physical address before memory is touched.', learnMore: 'memory-fundamentals' },
  { id: 'virtual-memory', term: 'Virtual memory', definition: 'Giving each program its own private view of memory, translated by the MMU onto real RAM.', learnMore: 'memory-fundamentals' },
  { id: 'acpi', term: 'ACPI', definition: 'Advanced Configuration and Power Interface: tables provided by the firmware that describe the machine\'s hardware, such as its interrupt controllers and CPU cores, plus a standard way to manage power.', learnMore: 'interrupt-controllers' },
  { id: 'calling-convention', term: 'Calling convention', definition: 'The rules for how functions pass arguments, return values and share registers. Assembly and C code must follow the same convention to call each other.', learnMore: 'c-and-assembly-for-kernels' },
  { id: 'context-switch', term: 'Context switch', definition: 'Saving the registers of the running thread and loading those of another, so the CPU carries on with the second thread.', learnMore: 'processes-and-threads' },
  { id: 'framebuffer', term: 'Framebuffer', definition: 'An area of memory whose contents are shown on the screen, one value per pixel.', learnMore: 'basic-output' },
  { id: 'gdt', term: 'Global descriptor table', aliases: ['GDT'], definition: 'An x86 table of segment descriptors. In 64-bit mode it mostly sets privilege levels and points to the TSS.', learnMore: 'gdt-and-tss' },
  { id: 'idt', term: 'Interrupt descriptor table', aliases: ['IDT'], definition: 'The x86 table that tells the CPU which handler to run for each interrupt and exception number.', learnMore: 'interrupts-and-exceptions' },
  { id: 'interrupt-controller', term: 'Interrupt controller', aliases: ['PIC', 'APIC'], definition: 'Hardware that collects interrupt signals from devices and delivers them to the CPU, such as the PIC and APIC on x86 or the GIC on ARM.', learnMore: 'interrupt-controllers' },
  { id: 'linker', term: 'Linker', definition: 'The tool that joins object files into one program, decides where each piece goes in memory and fills in the addresses between them.', learnMore: 'linkers-and-linker-scripts' },
  { id: 'object-file', term: 'Object file', definition: 'The output of compiling or assembling one source file: machine code plus a list of names it defines and needs, not yet linked.', learnMore: 'linkers-and-linker-scripts' },
  { id: 'section', term: 'Section', definition: 'A named part of an object file or program, such as .text for code, .data for initialised data and .bss for zeroed data.', learnMore: 'linkers-and-linker-scripts' },
  { id: 'thread', term: 'Thread', definition: 'One sequence of instructions being run, with its own registers and stack. A process can contain several threads sharing one address space.', learnMore: 'processes-and-threads' },
  { id: 'triple-fault', term: 'Triple fault', definition: 'What happens on x86 when the CPU cannot even handle a double fault. The CPU resets, so the machine appears to reboot.', learnMore: 'interrupts-and-exceptions' },
  { id: 'tss', term: 'Task state segment', aliases: ['TSS'], definition: 'An x86-64 structure that holds the stack pointers the CPU switches to when an interrupt arrives from user mode.', learnMore: 'gdt-and-tss' },
  { id: 'vfs', term: 'Virtual file system', aliases: ['VFS'], definition: 'The kernel layer that gives every file system the same interface, so programs can open files without knowing what kind of disk they are on.', learnMore: 'file-systems' },
]

const byId = new Map(glossary.map((t) => [t.id, t]))
export function getTerm(id: string): GlossaryTerm | undefined {
  return byId.get(id)
}
