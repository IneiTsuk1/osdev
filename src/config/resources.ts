// Books and other resources, and which chapters go with which page.
// Chapter references are checked against these exact editions. Descriptions
// are our own words; nothing from the books is reproduced on the site.

export interface Book {
  id: 'ostep' | 'osc' | 'stallings'
  /** Short name used in "Further reading" lists. */
  short: string
  title: string
  authors: string
  edition: string
  publisher: string
  year: string
  isbn?: string
  /** Official page for the book. */
  url: string
  free: boolean
  description: string
  bestFor: string
  /** Notes about other editions, so readers can find the right chapter. */
  editionNote: string
}

export const books: Book[] = [
  {
    id: 'ostep',
    short: 'OSTEP',
    title: 'Operating Systems: Three Easy Pieces',
    authors: 'Remzi H. Arpaci-Dusseau and Andrea C. Arpaci-Dusseau',
    edition: 'Version 0.90',
    publisher: 'Arpaci-Dusseau Books',
    year: '2015',
    url: 'https://ostep.org',
    free: true,
    description:
      'Organised around three ideas: virtualization (of the CPU and of memory), concurrency and persistence. Short chapters that start from a question, build the mechanism step by step, and end with exercises and simulators you can run.',
    bestFor: 'The first book to read. Friendly, precise and free, with very good chapters on scheduling, paging, locks and file systems.',
    editionNote:
      'Free to read online at ostep.org, where every chapter is a separate PDF. Newer versions renumber some chapters, so we list chapters by title.',
  },
  {
    id: 'osc',
    short: 'Silberschatz',
    title: 'Operating System Concepts',
    authors: 'Abraham Silberschatz, Peter Baer Galvin and Greg Gagne',
    edition: '8th edition',
    publisher: 'John Wiley & Sons',
    year: '2009',
    url: 'https://www.os-book.com',
    free: false,
    description:
      'The classic university textbook, often called "the dinosaur book". Covers every area of operating systems, from processes and memory to protection, security and distributed systems, with case studies of Linux and Windows.',
    bestFor: 'Broad, structured coverage of the theory, and the standard terms you will see in other books and courses.',
    editionNote:
      'Chapter numbers here are for the 8th edition. Later editions (the 10th is current) reorganise some chapters: look for the section with the same title.',
  },
  {
    id: 'stallings',
    short: 'Stallings',
    title: 'Operating Systems: Internals and Design Principles',
    authors: 'William Stallings',
    edition: '7th edition',
    publisher: 'Prentice Hall (Pearson)',
    year: '2012',
    isbn: '978-0-13-230998-1',
    url: 'https://williamstallings.com/OperatingSystems/',
    free: false,
    description:
      'A design-focused textbook that starts from the hardware (instruction execution, interrupts, the memory hierarchy) and compares how UNIX, Linux, Solaris and Windows solve each problem.',
    bestFor: 'Seeing how hardware and kernel design fit together, and how real systems differ.',
    editionNote: 'Chapter numbers here are for the 7th edition. Later editions (the 9th is current) keep a similar order.',
  },
]

export interface Reading {
  book: Book['id']
  /** Chapters or sections, as the book titles them. */
  parts: string[]
}

/** Further reading for each lesson or build step, by slug. */
export const furtherReading: Record<string, Reading[]> = {
  // Foundations
  'getting-started': [
    { book: 'ostep', parts: ['Introduction to Operating Systems'] },
    { book: 'osc', parts: ['Ch. 1 Introduction'] },
    { book: 'stallings', parts: ['Ch. 2 Operating System Overview'] },
  ],
  'computer-architecture': [
    { book: 'osc', parts: ['1.2 Computer-System Organization', '1.3 Computer-System Architecture'] },
    { book: 'stallings', parts: ['1.1 Basic Elements', '1.7 Direct Memory Access'] },
    { book: 'ostep', parts: ['I/O Devices'] },
  ],
  'cpu-fundamentals': [
    { book: 'stallings', parts: ['1.3 Instruction Execution'] },
    { book: 'ostep', parts: ['Mechanism: Limited Direct Execution'] },
  ],
  'memory-fundamentals': [
    { book: 'stallings', parts: ['1.5 The Memory Hierarchy', '1.6 Cache Memory'] },
    { book: 'ostep', parts: ['The Abstraction: Address Spaces'] },
    { book: 'osc', parts: ['8.1 Background'] },
  ],
  // Development environment
  'linkers-and-linker-scripts': [
    { book: 'stallings', parts: ['Appendix 7A Loading and Linking'] },
    { book: 'osc', parts: ['8.1 Background (address binding)'] },
  ],
  // Boot process
  'boot-process': [{ book: 'osc', parts: ['2.11 System Boot'] }],
  // Kernel fundamentals
  'kernel-introduction': [
    { book: 'osc', parts: ['Ch. 2 System Structures'] },
    { book: 'stallings', parts: ['Ch. 2 Operating System Overview'] },
    { book: 'ostep', parts: ['Mechanism: Limited Direct Execution'] },
  ],
  'basic-output': [{ book: 'osc', parts: ['13.2 I/O Hardware'] }],
  'gdt-and-tss': [
    { book: 'osc', parts: ['8.6 Segmentation', '8.7 Example: The Intel Pentium'] },
    { book: 'ostep', parts: ['Segmentation'] },
  ],
  'interrupts-and-exceptions': [
    { book: 'stallings', parts: ['1.4 Interrupts'] },
    { book: 'osc', parts: ['13.2 I/O Hardware (interrupts)'] },
    { book: 'ostep', parts: ['Mechanism: Limited Direct Execution'] },
  ],
  // Memory management
  'physical-memory-manager': [
    { book: 'stallings', parts: ['7.2 Memory Partitioning (including the buddy system)'] },
    { book: 'osc', parts: ['8.3 Contiguous Memory Allocation'] },
    { book: 'ostep', parts: ['Free-Space Management'] },
  ],
  'virtual-memory-manager': [
    { book: 'ostep', parts: ['Paging: Introduction', 'Paging: Faster Translations (TLBs)', 'Paging: Smaller Tables', 'Beyond Physical Memory: Mechanisms', 'Beyond Physical Memory: Policies'] },
    { book: 'osc', parts: ['8.4 Paging', '8.5 Structure of the Page Table', 'Ch. 9 Virtual-Memory Management'] },
    { book: 'stallings', parts: ['7.3 Paging', 'Ch. 8 Virtual Memory'] },
  ],
  'kernel-heap': [
    { book: 'ostep', parts: ['Interlude: Memory API', 'Free-Space Management'] },
    { book: 'osc', parts: ['9.8 Allocating Kernel Memory'] },
    { book: 'stallings', parts: ['8.4 Linux Memory Management'] },
  ],
  // Hardware interaction
  'interrupt-controllers': [
    { book: 'stallings', parts: ['1.4 Interrupts'] },
    { book: 'osc', parts: ['13.2 I/O Hardware'] },
  ],
  timers: [
    { book: 'ostep', parts: ['Mechanism: Limited Direct Execution (the timer interrupt)'] },
    { book: 'osc', parts: ['13.3 Application I/O Interface (clocks and timers)'] },
  ],
  keyboard: [
    { book: 'osc', parts: ['13.2 I/O Hardware', '13.4 Kernel I/O Subsystem'] },
    { book: 'stallings', parts: ['11.4 I/O Buffering'] },
  ],
  pci: [
    { book: 'osc', parts: ['13.2 I/O Hardware'] },
    { book: 'ostep', parts: ['I/O Devices'] },
  ],
  storage: [
    { book: 'ostep', parts: ['I/O Devices', 'Hard Disk Drives', 'Redundant Arrays of Inexpensive Disks (RAIDs)'] },
    { book: 'osc', parts: ['Ch. 12 Secondary-Storage Structure'] },
    { book: 'stallings', parts: ['Ch. 11 I/O Management and Disk Scheduling'] },
  ],
  // OS features
  'processes-and-threads': [
    { book: 'ostep', parts: ['The Abstraction: The Process', 'Interlude: Process API', 'Concurrency: An Introduction'] },
    { book: 'osc', parts: ['Ch. 3 Process Concept', 'Ch. 4 Multithreaded Programming'] },
    { book: 'stallings', parts: ['Ch. 3 Process Description and Control', 'Ch. 4 Threads'] },
  ],
  scheduling: [
    { book: 'ostep', parts: ['Scheduling: Introduction', 'Scheduling: The Multi-Level Feedback Queue', 'Scheduling: Proportional Share'] },
    { book: 'osc', parts: ['Ch. 5 Process Scheduling'] },
    { book: 'stallings', parts: ['Ch. 9 Uniprocessor Scheduling'] },
  ],
  'user-mode-and-system-calls': [
    { book: 'ostep', parts: ['Mechanism: Limited Direct Execution'] },
    { book: 'osc', parts: ['2.3 System Calls', '2.4 Types of System Calls'] },
  ],
  'loading-programs': [
    { book: 'ostep', parts: ['Interlude: Process API'] },
    { book: 'stallings', parts: ['Appendix 7A Loading and Linking'] },
    { book: 'osc', parts: ['3.3 Operations on Processes'] },
  ],
  'file-systems': [
    { book: 'ostep', parts: ['Interlude: Files and Directories', 'File System Implementation', 'Crash Consistency: FSCK and Journaling'] },
    { book: 'osc', parts: ['Ch. 10 File System', 'Ch. 11 Implementing File Systems'] },
    { book: 'stallings', parts: ['Ch. 12 File Management (12.10 Linux Virtual File System)'] },
  ],
  // Advanced systems
  multiprocessing: [
    { book: 'ostep', parts: ['Multiprocessor Scheduling (Advanced)', 'Locks', 'Common Concurrency Problems'] },
    { book: 'osc', parts: ['5.5 Multiple-Processor Scheduling', 'Ch. 6 Synchronization', 'Ch. 7 Deadlocks'] },
    { book: 'stallings', parts: ['Ch. 5 Concurrency: Mutual Exclusion and Synchronization', 'Ch. 6 Concurrency: Deadlock and Starvation', '10.1 Multiprocessor Scheduling'] },
  ],
  security: [
    { book: 'osc', parts: ['Ch. 14 System Protection', 'Ch. 15 System Security'] },
    { book: 'stallings', parts: ['Ch. 15 Computer Security Techniques (15.5 Dealing with Buffer Overflow Attacks)'] },
  ],
  networking: [
    { book: 'stallings', parts: ['Ch. 17 Network Protocols (online chapter)'] },
    { book: 'osc', parts: ['16.5 Communication Structure', '16.6 Communication Protocols'] },
  ],
  // Build your own OS
  'boot-your-kernel': [{ book: 'osc', parts: ['2.11 System Boot'] }],
  'print-to-serial-and-screen': [{ book: 'osc', parts: ['13.2 I/O Hardware (polling)'] }],
  'set-up-the-gdt-and-catch-exceptions': [
    { book: 'osc', parts: ['8.7 Example: The Intel Pentium'] },
    { book: 'stallings', parts: ['1.4 Interrupts'] },
    { book: 'ostep', parts: ['Mechanism: Limited Direct Execution'] },
  ],
  'find-and-allocate-physical-memory': [
    { book: 'osc', parts: ['8.1 Background', '8.3 Contiguous Memory Allocation'] },
    { book: 'ostep', parts: ['Free-Space Management'] },
    { book: 'stallings', parts: ['7.2 Memory Partitioning'] },
  ],
  'build-your-page-tables': [
    { book: 'ostep', parts: ['Paging: Introduction', 'Paging: Faster Translations (TLBs)', 'Paging: Smaller Tables'] },
    { book: 'osc', parts: ['8.4 Paging', '8.5 Structure of the Page Table'] },
    { book: 'stallings', parts: ['7.3 Paging', '8.1 Hardware and Control Structures'] },
  ],
  'add-a-kernel-heap': [
    { book: 'ostep', parts: ['Interlude: Memory API', 'Free-Space Management'] },
    { book: 'osc', parts: ['9.8 Allocating Kernel Memory'] },
  ],
  'handle-interrupts-and-count-time': [
    { book: 'stallings', parts: ['1.4 Interrupts'] },
    { book: 'osc', parts: ['13.2 I/O Hardware', '13.3.3 Clocks and Timers'] },
    { book: 'ostep', parts: ['I/O Devices', 'Mechanism: Limited Direct Execution (the timer interrupt)'] },
  ],
  'read-the-keyboard': [
    { book: 'osc', parts: ['13.2 I/O Hardware', '13.4 Kernel I/O Subsystem'] },
    { book: 'stallings', parts: ['11.4 I/O Buffering'] },
  ],
  'find-devices-on-the-pci-bus': [{ book: 'osc', parts: ['13.2 I/O Hardware'] }],
  'read-and-write-the-disk': [
    { book: 'ostep', parts: ['I/O Devices', 'Hard Disk Drives'] },
    { book: 'osc', parts: ['13.2 I/O Hardware'] },
    { book: 'stallings', parts: ['11.2 Organization of the I/O Function'] },
  ],
  'read-files-from-a-fat32-disk': [
    { book: 'ostep', parts: ['File System Implementation'] },
    { book: 'osc', parts: ['11.4 Allocation Methods'] },
  ],
  'create-and-schedule-kernel-threads': [
    { book: 'ostep', parts: ['The Abstraction: The Process', 'Mechanism: Limited Direct Execution', 'Concurrency: An Introduction', 'Scheduling: Introduction'] },
    { book: 'osc', parts: ['3.1 Process Concept', '4.1 Overview', '5.3 Scheduling Algorithms'] },
    { book: 'stallings', parts: ['3.2 Process States', '4.1 Processes and Threads', '9.2 Scheduling Algorithms'] },
  ],
  'sleep-wait-and-lock': [
    { book: 'ostep', parts: ['Concurrency: An Introduction', 'Locks', 'Condition Variables'] },
    { book: 'osc', parts: ['6.2 The Critical-Section Problem', '6.5 Semaphores'] },
    { book: 'stallings', parts: ['5.1 Principles of Concurrency', '5.2 Mutual Exclusion: Hardware Support'] },
  ],
  'enter-user-mode-and-add-system-calls': [
    { book: 'ostep', parts: ['Mechanism: Limited Direct Execution'] },
    { book: 'osc', parts: ['1.5 Operating-System Operations', '2.3 System Calls', '2.4 Types of System Calls'] },
  ],
  'run-programs-from-the-disk': [
    { book: 'ostep', parts: ['Interlude: Process API'] },
    { book: 'osc', parts: ['3.3 Operations on Processes'] },
  ],
  'give-each-program-its-own-memory': [
    { book: 'ostep', parts: ['The Abstraction: Address Spaces', 'Paging: Introduction'] },
    { book: 'osc', parts: ['8.4 Paging'] },
    { book: 'stallings', parts: ['3.4 Process Control'] },
  ],
  'add-a-virtual-file-system': [
    { book: 'osc', parts: ['10.4 File-System Mounting', '11.2.3 Virtual File Systems'] },
    { book: 'stallings', parts: ['12.10 Linux Virtual File System'] },
  ],
  'read-an-ext2-disk': [
    { book: 'ostep', parts: ['File System Implementation', 'Fast File System'] },
    { book: 'osc', parts: ['11.1 File-System Structure', '11.4 Allocation Methods'] },
    { book: 'stallings', parts: ['12.9 UNIX File Management'] },
  ],
  'write-files-to-ext2': [
    { book: 'ostep', parts: ['File System Implementation', 'Crash Consistency: FSCK and Journaling'] },
    { book: 'osc', parts: ['11.3 Directory Implementation', '11.5 Free-Space Management'] },
  ],
  'let-programs-use-files': [
    { book: 'ostep', parts: ['Interlude: Files and Directories'] },
    { book: 'osc', parts: ['10.1 File Concept', '10.2 Access Methods'] },
    { book: 'stallings', parts: ['12.2 File Organization and Access'] },
  ],
  // Extra 1: a better terminal
  'edit-the-command-line': [
    { book: 'ostep', parts: ['I/O Devices'] },
    { book: 'osc', parts: ['13.3.1 Block and Character Devices'] },
    { book: 'stallings', parts: ['11.4 I/O Buffering'] },
  ],
  'know-where-you-are': [
    { book: 'ostep', parts: ['Interlude: Files and Directories'] },
    { book: 'osc', parts: ['10.3.5 Tree-Structured Directories'] },
    { book: 'stallings', parts: ['12.4 File Directories'] },
  ],
  'work-with-files-and-text': [
    { book: 'ostep', parts: ['Interlude: Files and Directories'] },
    { book: 'osc', parts: ['10.3 Directory and Disk Structure'] },
    { book: 'stallings', parts: ['12.4 File Directories'] },
  ],
  'connect-commands': [
    { book: 'ostep', parts: ['Interlude: Process API'] },
    { book: 'osc', parts: ['3.6.3 Pipes'] },
    { book: 'stallings', parts: ['6.7 UNIX Concurrency Mechanisms'] },
  ],
  'chain-and-redirect': [
    { book: 'ostep', parts: ['Interlude: Process API (5.4 Why? Motivating The API)'] },
    { book: 'osc', parts: ['3.6.3 Pipes'] },
  ],
  'use-variables': [{ book: 'osc', parts: ['21.4.1.2 Process Environment'] }],
  'give-programs-standard-io': [
    { book: 'ostep', parts: ['Interlude: Process API'] },
    { book: 'osc', parts: ['21.4.1.2 Process Environment', '3.6.3 Pipes'] },
  ],
  'link-files': [
    { book: 'ostep', parts: ['Interlude: Files and Directories (39.13 Hard Links, 39.14 Symbolic Links)'] },
    { book: 'osc', parts: ['10.3.6 Acyclic-Graph Directories'] },
    { book: 'stallings', parts: ['12.9 UNIX File Management'] },
  ],
  'pack-files-with-tar': [{ book: 'ostep', parts: ['Interlude: Files and Directories'] }],
  'wake-the-other-cpus': [
    { book: 'ostep', parts: ['10.1 Background: Multiprocessor Architecture', '29.1 Concurrent Counters (per-CPU counters)'] },
    { book: 'osc', parts: ['1.3 Computer-System Architecture (multiprocessor systems)'] },
    { book: 'stallings', parts: ['4.3 Multicore and Multithreading'] },
  ],
  'schedule-on-every-cpu': [
    { book: 'ostep', parts: ['10 Multiprocessor Scheduling (Advanced): 10.2 to 10.5', '28.7 Building A Working Spin Lock'] },
    { book: 'osc', parts: ['5.5 Multiple-Processor Scheduling', '6.4 Synchronization Hardware'] },
    { book: 'stallings', parts: ['10.1 Multiprocessor Scheduling', '5.2 Mutual Exclusion: Hardware Support'] },
  ],
  'share-work-between-cpus': [
    { book: 'ostep', parts: ['10.3 One Final Issue: Cache Affinity', '10.5 Multi-Queue Scheduling'] },
    { book: 'osc', parts: ['5.5.2 Processor Affinity', '5.5.3 Load Balancing'] },
    { book: 'stallings', parts: ['10.1 Multiprocessor Scheduling'] },
  ],
  'sleep-while-waiting-for-a-lock': [
    { book: 'ostep', parts: ['28.12 Too Much Spinning: What Now?', '28.14 Using Queues: Sleeping Instead Of Spinning'] },
    { book: 'osc', parts: ['6.5 Semaphores (mutex locks are binary semaphores)'] },
    { book: 'stallings', parts: ['5.3 Semaphores (mutexes)'] },
  ],
  'route-interrupts-with-the-io-apic': [
    { book: 'ostep', parts: ['36.4 Lowering CPU Overhead With Interrupts'] },
    { book: 'osc', parts: ['13.2 I/O Hardware (interrupts)'] },
    { book: 'stallings', parts: ['1.4 Interrupts'] },
  ],
  'shoot-down-stale-tlb-entries': [
    { book: 'ostep', parts: ['19 Paging: Faster Translations (TLBs)'] },
    { book: 'osc', parts: ['8.4.2 Hardware Support (the TLB)'] },
    { book: 'stallings', parts: ['8.1 Hardware and Control Structures (translation lookaside buffer)'] },
  ],
  'stop-the-kernel-using-user-memory': [
    { book: 'osc', parts: ['15.2 Program Threats'] },
    { book: 'stallings', parts: ['15.5 Dealing with Buffer Overflow Attacks: Run-Time Defenses (executable address space protection)'] },
  ],
  'guard-kernel-stacks': [
    { book: 'stallings', parts: ['15.5 Dealing with Buffer Overflow Attacks: Run-Time Defenses (guard pages)', '7.5 Security Issues: Buffer Overflow Attacks', '15.5 Dealing with Buffer Overflow Attacks: Compile-Time Defenses (stack protection)'] },
    { book: 'osc', parts: ['15.2.4 Stack and Buffer Overflow'] },
  ],
  'randomise-the-user-stack': [{ book: 'stallings', parts: ['15.5 Dealing with Buffer Overflow Attacks: Run-Time Defenses (address space randomization)'] }],
  'send-interrupts-as-messages': [
    { book: 'ostep', parts: ['36.4 Lowering CPU Overhead With Interrupts'] },
    { book: 'osc', parts: ['13.2.2 Interrupts'] },
  ],
  'balance-interrupts-across-cpus': [
    { book: 'osc', parts: ['5.5.3 Load Balancing'] },
    { book: 'stallings', parts: ['10.1 Multiprocessor Scheduling'] },
  ],
  'keep-the-tlb-warm-with-pcids': [
    { book: 'ostep', parts: ['19.5 TLB Issue: Context Switches'] },
    { book: 'osc', parts: ['8.4.2 Hardware Support (the TLB and ASIDs)'] },
    { book: 'stallings', parts: ['8.1 Hardware and Control Structures (translation lookaside buffer)'] },
  ],
  'handle-nmis-safely': [
    { book: 'osc', parts: ['13.2.2 Interrupts (maskable and nonmaskable)'] },
    { book: 'stallings', parts: ['1.4 Interrupts'] },
  ],
  'send-and-receive-network-frames': [
    { book: 'ostep', parts: ['36.5 More Efficient Data Movement With DMA'] },
    { book: 'osc', parts: ['13.2.3 Direct Memory Access', '13.3.2 Network Devices'] },
    { book: 'stallings', parts: ['17.2 The TCP/IP Protocol Architecture'] },
  ],
  'ping-other-machines': [
    { book: 'osc', parts: ['16.6 Communication Protocols', '16.9 An Example: Networking'] },
    { book: 'stallings', parts: ['17.2 The TCP/IP Protocol Architecture'] },
  ],
  'send-udp-and-get-an-address': [
    { book: 'ostep', parts: ['47.2 Unreliable Communication Layers'] },
    { book: 'osc', parts: ['16.9 An Example: Networking'] },
    { book: 'stallings', parts: ['17.2 The TCP/IP Protocol Architecture'] },
  ],
  'serve-web-pages-over-tcp': [
    { book: 'ostep', parts: ['47.3 Reliable Communication Layers'] },
    { book: 'osc', parts: ['3.6.1 Sockets', '16.5.4 Connection Strategies'] },
    { book: 'stallings', parts: ['17.3 Sockets'] },
  ],
  'make-tcp-fast-and-complete': [
    { book: 'ostep', parts: ['47.3 Reliable Communication Layers'] },
    { book: 'osc', parts: ['16.6 Communication Protocols'] },
    { book: 'stallings', parts: ['17.2 The TCP/IP Protocol Architecture'] },
  ],
  'give-programs-sockets': [
    { book: 'ostep', parts: ['47.2 Unreliable Communication Layers (a UDP client and server with sockets)'] },
    { book: 'osc', parts: ['3.6.1 Sockets'] },
    { book: 'stallings', parts: ['17.3 Sockets', '17.4 Linux Networking'] },
  ],
  'draw-fast-with-a-back-buffer': [
    { book: 'ostep', parts: ['36.6 Methods Of Device Interaction (memory-mapped I/O)'] },
    { book: 'osc', parts: ['13.2 I/O Hardware (the memory-mapped graphics controller)'] },
    { book: 'stallings', parts: ['11.4 I/O Buffering (double buffering)'] },
  ],
  'add-a-mouse-pointer': [
    { book: 'ostep', parts: ['36.4 Lowering CPU Overhead With Interrupts'] },
    { book: 'osc', parts: ['13.2.2 Interrupts', '13.3.1 Block and Character Devices'] },
    { book: 'stallings', parts: ['11.1 I/O Devices'] },
  ],
  'build-a-desktop-with-windows': [
    { book: 'osc', parts: ['2.2.2 Graphical User Interfaces'] },
  ],
  'let-programs-open-windows': [
    { book: 'osc', parts: ['2.2.2 Graphical User Interfaces', '13.3.4 Blocking and Nonblocking I/O'] },
  ],
}

export function bookById(id: Book['id']): Book {
  const b = books.find((x) => x.id === id)
  if (!b) throw new Error(`Unknown book ${id}`)
  return b
}

export interface OnlineResource {
  title: string
  url: string
  description: string
}

/** Free references the lessons cite most often. */
export const onlineResources: OnlineResource[] = [
  { title: 'OSDev Wiki', url: 'https://wiki.osdev.org', description: 'The community wiki for hobby OS developers: tutorials, hardware notes and lots of practical detail.' },
  { title: 'Intel 64 and IA-32 Architectures Software Developer’s Manuals', url: 'https://www.intel.com/content/www/us/en/developer/articles/technical/intel-sdm.html', description: 'The official description of every x86 instruction, register and table. Volume 3 covers what a kernel needs.' },
  { title: 'Limine boot protocol', url: 'https://github.com/Limine-Bootloader/limine-protocol', description: 'The specification of the bootloader used in the build guide: requests, responses and the machine state your kernel starts in.' },
  { title: 'xv6, MIT\u2019s teaching operating system', url: 'https://github.com/mit-pdos/xv6-riscv', description: 'A small, complete Unix-like kernel for RISC-V, used in MIT\u2019s operating systems course, with a free companion book that walks through its source code.' },
]
