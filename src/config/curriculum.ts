// Plain data with relative imports only: the build-time content plugin reads it too.
import type { Difficulty } from '../types/content.ts'

export interface Stage {
  id: string
  title: string
  difficulty: Difficulty
  summary: string
  /** A concrete thing the reader can build or do after finishing the stage. */
  milestone: string
}

/** The learning path, in order. A lesson's `category` must be one of these ids. */
export const stages: Stage[] = [
  {
    id: 'foundations',
    title: 'Foundations',
    difficulty: 'beginner',
    summary: 'What an operating system is, and how the CPU, memory and devices fit together.',
    milestone: 'Explain what happens, part by part, when a computer runs a program.',
  },
  {
    id: 'development-environment',
    title: 'Development environment',
    difficulty: 'beginner',
    summary: 'C and assembly for kernels, cross-compilers, linkers, emulators and debuggers.',
    milestone: 'Build a freestanding program and step through it in QEMU with GDB.',
  },
  {
    id: 'boot-process',
    title: 'Boot process',
    difficulty: 'intermediate',
    summary: 'Firmware, bootloaders, kernel entry and linker scripts.',
    milestone: 'Boot your own kernel and print a message.',
  },
  {
    id: 'kernel-fundamentals',
    title: 'Kernel fundamentals',
    difficulty: 'intermediate',
    summary: 'Kernel design, interrupts, exceptions, descriptor tables and basic output.',
    milestone: 'Catch a CPU exception and print what went wrong instead of rebooting.',
  },
  {
    id: 'memory-management',
    title: 'Memory management',
    difficulty: 'intermediate',
    summary: 'Physical memory, virtual memory, paging, allocation and address translation.',
    milestone: 'Map pages on demand and allocate memory with your own kmalloc.',
  },
  {
    id: 'hardware-interaction',
    title: 'Hardware interaction',
    difficulty: 'advanced',
    summary: 'Device drivers, PCI, timers, storage, keyboard and talking to hardware.',
    milestone: 'Read a key press and a disk sector with your own drivers.',
  },
  {
    id: 'os-features',
    title: 'Operating system features',
    difficulty: 'advanced',
    summary: 'Processes, threads, scheduling, file systems, system calls and user space.',
    milestone: 'Run two user programs at once that make system calls.',
  },
  {
    id: 'advanced-systems',
    title: 'Advanced systems',
    difficulty: 'expert',
    summary: 'Multicore, security, networking, graphics and performance.',
    milestone: 'Bring up a second CPU core and schedule work on it.',
  },
]

export interface ReferenceCategory {
  id: string
  title: string
  summary: string
}

/** Reference library sections. A reference document's `category` must be one of these ids. */
export const referenceCategories: ReferenceCategory[] = [
  { id: 'cpu', title: 'CPU', summary: 'Registers, modes, privilege levels and instructions.' },
  { id: 'assembly', title: 'Assembly and binaries', summary: 'Calling conventions, inline assembly and the ELF executable format.' },
  { id: 'bootloaders', title: 'Bootloaders', summary: 'Boot protocols, headers and the state they leave the machine in.' },
  { id: 'interrupts', title: 'Interrupts', summary: 'Descriptor tables, controllers and exception numbers.' },
  { id: 'memory', title: 'Memory', summary: 'Paging structures, address translation and memory maps.' },
  { id: 'filesystems', title: 'File systems', summary: 'On-disk formats and the virtual file system layer.' },
  { id: 'drivers', title: 'Drivers and firmware', summary: 'Device registers, buses, protocols and ACPI tables.' },
]

export interface BuildPart {
  id: string
  title: string
  summary: string
  /** What the reader's OS can do at the end of the part. */
  result: string
  /** An optional add-on, listed under "Extra features" after the main parts. */
  extra?: boolean
  /** A harder topic, listed under "Advanced" after the extra features. */
  advanced?: boolean
}

/** Parts of the "Build your own OS" guide. A build step's `category` must be one of these ids. */
export const buildParts: BuildPart[] = [
  {
    id: 'first-boot',
    title: 'Boot and say hello',
    summary: 'Install the tools, boot a kernel of your own, and print text to the serial port and the screen.',
    result: 'Your kernel boots in QEMU and prints messages on the screen.',
  },
  {
    id: 'cpu-setup',
    title: 'Take charge of the CPU',
    summary: 'Replace the bootloader\'s CPU tables with your own and catch the CPU\'s errors.',
    result: 'Your kernel owns its GDT and IDT and shows a clear panic screen instead of rebooting.',
  },
  {
    id: 'memory',
    title: 'Manage memory',
    summary: 'Track free RAM, build page tables and add a heap so the kernel can allocate memory.',
    result: 'Your kernel can allocate and free memory at run time.',
  },
  {
    id: 'hardware',
    title: 'Talk to hardware',
    summary: 'Hardware interrupts, a timer and the keyboard.',
    result: 'Your kernel reacts to key presses and keeps time.',
  },
  {
    id: 'storage',
    title: 'Store data',
    summary: 'Find devices on the PCI bus, read and write a disk, and read files from a FAT32 file system.',
    result: 'Your kernel lists folders and prints files from a real disk.',
  },
  {
    id: 'tasks',
    title: 'Run many tasks',
    summary: 'Kernel threads, a round-robin scheduler driven by the timer, sleeping, blocking and locks.',
    result: 'Your kernel runs background jobs while the shell stays responsive.',
  },
  {
    id: 'user-mode',
    title: 'Run programs in user mode',
    summary: 'Ring 3, system calls, an ELF loader for programs on the disk, and a separate address space for each process.',
    result: 'Your kernel runs C programs from the disk as isolated processes.',
  },
  {
    id: 'file-systems',
    title: 'Upgrade the file system',
    summary: 'A virtual file system, a second disk formatted with ext2, writing files, and file system calls for programs.',
    result: 'Your kernel reads and writes a real ext2 disk, and programs can open, read and write files.',
  },
  {
    id: 'better-terminal',
    title: 'A better terminal',
    summary: 'A line editor with history and Tab completion, a working directory, everyday file and text commands, and a small shell language with pipes and redirection.',
    result: 'Your shell feels like a real terminal: cd, ls -l, cp, mv, find, grep, &&, |, > and wildcards all work.',
    extra: true,
  },
  {
    id: 'unix-shell',
    title: 'A Unix-style shell',
    summary: 'The rest of the shell language (||, ;, <, 2>), variables and the environment, and standard input, output and error for user programs.',
    result: 'Programs take part in pipes and redirects, read typed input until Ctrl+D, and report exit codes in $?.',
    extra: true,
  },
  {
    id: 'bigger-tools',
    title: 'Bigger tools',
    summary: 'A full-screen text editor, symbolic and hard links in ext2, and tar archives that Linux can read.',
    result: 'You can edit files on screen, link files with ln and ln -s, and pack and unpack directory trees with tar.',
    extra: true,
  },
  {
    id: 'smp',
    title: 'Use every CPU',
    summary: 'Wake the other processors, give each its own data, timer and run queue, let them interrupt each other, route device interrupts to any of them, and keep locks and TLBs right across all of them.',
    result: 'Your kernel runs threads and programs on every CPU at the same time, balances work between them, sleeps on long locks, and unmaps memory safely.',
    advanced: true,
  },
  {
    id: 'security',
    title: 'Protect the kernel',
    summary: 'Turn kernel bugs that an attacker could use into loud crashes: SMEP and SMAP, guard pages under kernel stacks, stack canaries, and a random stack for every program.',
    result: 'Buggy system calls, stack overflows and stack smashing are caught as they happen, and no two runs of a program put its stack in the same place.',
    advanced: true,
  },
  {
    id: 'scale',
    title: 'Scale to many CPUs',
    summary: 'Send device interrupts straight to the right CPU with MSI and MSI-X, balance them automatically, keep the TLB warm across switches with global pages and PCIDs, and handle NMIs with a paranoid entry.',
    result: 'A network card interrupts four CPUs at once, a balancer moves interrupts away from busy CPUs, programs give memory back without any IPIs, and every CPU answers an NMI, even with interrupts off.',
    advanced: true,
  },
  {
    id: 'network',
    title: 'Talk to the network',
    summary: 'Drive the e1000e network card with DMA rings, then build a network stack one layer at a time: Ethernet and ARP, IPv4 and ICMP, UDP with DHCP and DNS, a TCP with congestion control, and sockets for user programs.',
    result: 'The kernel gets its address by DHCP, answers ping, looks names up, downloads and serves a megabyte in under a second, and a web server running as an ordinary program serves pages to your own browser.',
    advanced: true,
  },
  {
    id: 'graphics',
    title: 'Draw graphics and windows',
    summary: 'Draw shapes and text into a back buffer, read the PS/2 mouse, show pictures with see-through colours, build a desktop with a compositor, and let user programs open windows of their own.',
    result: 'A desktop with a wallpaper and draggable windows: the shell runs in a terminal window, and programs in user mode draw and animate in windows beside it.',
    advanced: true,
  },
]

/** Which list on the build page a part belongs to. */
export type BuildPartGroup = 'main' | 'extra' | 'advanced'

export function buildPartGroup(part: BuildPart): BuildPartGroup {
  if (part.advanced) return 'advanced'
  return part.extra ? 'extra' : 'main'
}

const groupWord: Record<BuildPartGroup, string> = { main: 'Part', extra: 'Extra', advanced: 'Advanced' }
const groupBadge: Record<BuildPartGroup, string> = { main: '', extra: 'E', advanced: 'A' }

function numberInGroup(part: BuildPart): number {
  const group = buildPartGroup(part)
  return buildParts.filter((p) => buildPartGroup(p) === group).indexOf(part) + 1
}

/** "Part 3" for a main part, "Extra 1" for an extra one, "Advanced 1" for an advanced one. */
export function buildPartLabel(part: BuildPart): string {
  return `${groupWord[buildPartGroup(part)]} ${numberInGroup(part)}`
}

/** The short badge on the build page: "3", "E1" or "A1". */
export function buildPartBadge(part: BuildPart): string {
  return `${groupBadge[buildPartGroup(part)]}${numberInGroup(part)}`
}
