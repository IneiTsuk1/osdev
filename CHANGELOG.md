# Changelog

## 0.19.0

Advanced 5, draw graphics and windows: five new steps (52 to 56), each built and tested in QEMU, with screenshots.

- Step 52, draw fast with a back buffer: `gfx.c` with clipped rectangles, Bresenham lines, midpoint circles, scaled text and blits; a back buffer presented whole or by rectangles; the console pauses while graphics own the screen. `gfx` and `gfx balls [N] [dirty]` (whole screen about 430 frames a second, dirty rectangles about 5,300 in QEMU)
- Step 53, add a mouse pointer: the 8042's second port, 3-byte packets with 9-bit movements, the keyboard leaves mouse bytes alone (status bit 5), a software pointer drawn only on the screen, and `paint`
- Step 54, show pictures with transparency: a BMP loader that checks every number (24-bit, and 32-bit with bit fields and alpha), alpha blending with rounding, nearest-neighbour scaling, and `view`
- Step 55, build a desktop with windows: a compositor thread with damage tracking, windows with shadows, title bars and close boxes, dragging and raising, a clock window, and the shell in a terminal window; keys go to the window on top. `desktop` and `windows`
- Step 56, let programs open windows: `window`, `draw` and `event` system calls (22 to 24), a window as a file descriptor, an event queue per window, mouse capture, and the user programs `sketch` and `bounce`
- `tools/make_pictures.py` draws the example pictures

## 0.18.2

Fixes from a second external code review. As before, each finding was checked against the code; the real ones are fixed where the code first appears and carried through to step 51, with the pages updated (BUGS.md 12 to 17).

- Step 19 on: ext2 checks the superblock before using it (`superblock_problem`), and refuses block and inode numbers outside the file system
- Step 48 on: DNS answers must repeat our question exactly; only A records for our name count, CNAMEs are followed, pointer loops and truncated answers are refused
- Step 50 on: TCP checks that a segment is inside the receive window before using it, ignores ACKs for bytes never sent, takes the peer's window only from newer segments (SND.WL1/WL2), and acknowledges an early FIN at once
- Step 51: `accept` checks the address pointer before taking a connection, and closes the new file number if the copy fails

## 0.18.1

Fixes from an external code review of step 49. Each finding was checked against the code first; the real ones are fixed where the code first appears and carried through to step 51, with the pages updated. Details and the rest of the findings are in BUGS.md (6 to 13).

- Step 7 on: `kmalloc` refuses sizes so big that rounding up to 16 would wrap
- Step 11 on: the ATA range check is done in 64 bits, so a sector number near 2^32 can no longer wrap past it
- Step 16 on: the ELF loader refuses writable-and-executable segments, segments with different rights on one page, and an entry point outside the code
- Step 19 on: ext2 checks every directory entry (`entry_ok`) before following it, and step 24's `set_parent` checks `.` and `..` before writing
- Step 36 on: the ATA driver has its own mutex, so the `sector` and `write` commands cannot interleave with file system disk access

## 0.18.0

The four "What real kernels add" boxes of Advanced 4, built: small fixes in steps 46 to 48, and two new steps (50 and 51).

- Step 46: ARP answers expire after 60 seconds, and `arp` shows how old each one is
- Step 47: the net thread keeps frames that wait for an ARP answer and sends them when it comes, instead of dropping them. MAC addresses are no longer learned from IP packets (a forged packet could redirect traffic). All IPv4 frames go through `net_send_ipv4`. New command `arp -d`
- Step 48: datagrams for closed ports get ICMP "port unreachable", and the ones we get are reported. A DNS client (`dns.c`), a new `host` command, and `ping` and `udpsend` take names
- Step 49 carries these changes
- New step 50, make TCP fast and complete: a sliding window, slow start, congestion avoidance and fast retransmit, timeouts from round trips measured with the TSC (RFC 6298, Karn's rule), out-of-order segments kept, Nagle, delayed ACKs, zero-window probes, TIME_WAIT, and `tcp_connect`. A 1 MiB file is served in 0.8 s instead of 9.5 s. New command `fetch`, and a "lose some segments" tip
- New step 51, give programs sockets: `socket`, `bind`, `listen`, `accept`, `connect`, `sendto`, `recvfrom` and `timeout` system calls on file descriptors, a fourth system call argument in `r10`, UDP queues, and sockets closed for programs that end or are killed. The web server moves out of the kernel into `user/httpd.c` (`start httpd`), with `get` (a web client) and `nslookup` (a DNS resolver reading `/etc/resolv.conf`) as user programs
- Book pointers for steps 50 and 51 on the Resources page

## 0.17.0

Build your own OS: a new part, Advanced 4, talk to the network (steps 46 to 49).

- Step 46 gives QEMU's e1000e card receive and transmit rings of DMA descriptors, wakes a net thread from the receive queue's MSI-X interrupt, and adds Ethernet and ARP. New commands `ifconfig` and `arp`
- Step 47 adds IPv4 with the Internet checksum, next-hop choice through the gateway, and ICMP echo, so `ping` works both ways (tested with two QEMUs on a socket network). The Makefile's network options move into a `NIC` variable. New command `ping`, and `ifconfig IP`
- Step 48 adds UDP with port handlers, a DHCP client that runs at boot, and an echo service on port 7 reachable from the host through `hostfwd`. New commands `dhcp` and `udpsend`
- Step 49 adds a small server-only TCP (handshake, window, retransmission with a doubling timeout, FIN in both directions) and a web server that serves `/www` and a `/status` page, tested with curl and a browser. New command `netstat`
- Step 45 now points to Advanced 4, and the Networking lesson links to it
- Book pointers for the new steps on the Resources page

## 0.16.0

Two more "What real kernels add" ideas, built into existing steps.

- Step 40 gives every thread its own stack canary. The compiler reads it from `gs:16`, a slot in each CPU's `struct cpu` that the scheduler fills on every switch (`-mstack-protector-guard=tls`, with the kernel built for the `x86_64-unknown-linux-gnu` target, since clang ignores the option on `none`). New command `canary`. Steps 41 to 45 carry the change
- Step 45 keeps a second NMI from landing inside the first: exceptions that return into an NMI handler use `popfq` and `ret` instead of `iretq`. Debug exceptions and machine checks get the same paranoid entry on IST stacks 3 and 4, with machine checks switched on (CR4.MCE) and tested with QEMU's `mce` monitor command. New commands `nmi nested [unsafe]` and `traps [step]`, and a `trap` program

## 0.15.0

Review of the whole build guide, and fewer, longer steps (54 down to 45).

- Nine pairs of short steps were combined into one page each: serial and screen output (now step 3), the GDT and exceptions (4), the memory map and frame allocator (5), hardware interrupts and the timer (8), kernel threads and the scheduler (13), user mode and system calls (15), waking the CPUs and per-CPU data (32), guard pages and canaries (40), and MSI and MSI-X (42). Each keeps a "Build and run so far" checkpoint halfway through. Every later step, link, example folder and code comment was renumbered; older entries below keep the old numbers
- Links to the old pages redirect to the right section of the new one
- Every example (steps 2 to 45) was rebuilt, booted and checked against its page. New BUGS.md lists one open bug, with steps to reproduce
- Fixed checkpoints and wording: the edit-the-command-line output, the editor's save question (`y` then Enter), and a note that irqbalance's choice between equally idle CPUs varies

## 0.14.0

Build your own OS: a new part, Advanced 3, scale to many CPUs (steps 50 to 54).

- Step 50 finds a PCI device's MSI capability and sends QEMU's `edu` device's interrupt straight to any CPU's local APIC. New command `msi`
- Step 51 fills in the e1000e network card's MSI-X table, so its four queues interrupt four CPUs on four vectors. New command `queues`
- Step 52 adds an irqbalance kernel thread that measures CPU load and interrupt rates once a second and moves I/O APIC, MSI and MSI-X interrupts off busy CPUs. New command `irqbalance`
- Step 53 marks kernel pages global, tags each program's TLB entries with a PCID when the CPU has them, and adds a `memory` system call whose frees are flushed once per call, here, with other CPUs flushing lazily and no IPIs. New program `memtest` and command `tlb`
- Step 54 handles NMIs on their own IST stack with a paranoid entry (`rdmsr` of `IA32_GS_BASE`, or `rdgsbase`/`wrgsbase` with FSGSBASE), switches FSGSBASE on, and saves each program's FS and GS bases. New program `gsbase` and commands `nmi` and `fsgsbase`
- Steps 39, 44, 45 and 49 point to the new steps
- Book pointers for the new steps on the Resources page

## 0.13.0

Build your own OS: Advanced 1 grows to step 45, and a new part, Advanced 2, protect the kernel (steps 46 to 49).

- Step 41: the console keeps 1000 lines of scrollback. Page Up and Page Down scroll a line at a time through output that has left the screen, such as the top of `help`; new output or any key returns to the live screen, and `clear` forgets everything before it
- Step 42 gives each CPU its own run queue and lock. Woken threads go back to the CPU they ran on (cache affinity), new threads go to the least busy CPU, and idle CPUs steal waiting threads. `cpus` shows each queue and the steals
- Step 43 adds a mutex that hands itself to waiters in order, and uses it for the file system, so disk reads no longer spin with interrupts off. New commands `readers` and `locks`
- Step 44 finds the I/O APIC through the ACPI RSDP, XSDT and MADT, follows the interrupt source overrides, switches the 8259 PICs off, and adds `irqs` to send an IRQ to any CPU
- Step 45 adds cross-CPU function calls and TLB shootdowns, and lets the heap give pages back. `tlbdemo` shows a real stale TLB entry on another CPU; `heapdemo` grows and shrinks the heap
- Step 46 turns on SMEP and SMAP, routes every user memory access through `copy_from_user` and `copy_to_user`, clears AC on every interrupt, and ends the program when a kernel bug is caught. New program `exploit` and command `protect`
- Step 47 puts every kernel thread stack in its own slot with an unmapped guard page, and catches an overflow in the double fault handler. New command `overflow`
- Step 48 compiles the kernel with `-fstack-protector-strong` and a canary from RDRAND. New command `smash`
- Step 49 starts each program's stack at a random page in a 256 MiB window. New program `where` and command `aslr`
- Book pointers for the new steps on the Resources page

## 0.12.0

Build your own OS: a new "Advanced" area after the extra features, starting with Advanced 1, use every CPU (steps 38 to 41).

- Step 38 asks Limine to start the other CPUs, gives each one its own stack, GDT, TSS and double fault stack, moves it onto the kernel's page tables in a few lines of assembly, and adds a `cpus` command. QEMU now runs with `-smp 4`
- Step 39 points each CPU's GS base at its own `struct cpu`, so `cpu_current()` is one instruction, and adds `swapgs` on every way into and out of user mode. A new program, `gs`, shows that user mode cannot reach the kernel's GS
- Step 40 adds a local APIC driver: each CPU's own timer, calibrated against the PIT, at 100 Hz; IPIs through the interrupt command register; spurious interrupts; and an `ipi` command
- Step 41 runs threads on every CPU: one scheduler lock handed across the context switch, a current and idle thread per CPU, time slices from each CPU's own timer, IPIs to wake idle CPUs, fixes for lost wake-ups, half-built threads and killing a thread that runs on another CPU, and locks for the keyboard buffer and the PMM. Four prime counts finish in the time one took; the race demo now loses updates for real. New program `spin`
- The build page lists parts in three groups: the main parts, extra features and advanced. Labels are "Part N", "Extra N" (E1) and "Advanced N" (A1)
- Book pointers for the new steps on the Resources page

## 0.11.1: reference library

The reference library now covers every category, with 21 new pages checked against primary sources.

- CPU: x86-64 registers, control registers and MSRs (with `syscall`/`sysret` and `cpuid` bits); GDT, segment descriptors and the 64-bit TSS
- Assembly and binaries: System V AMD64 calling convention; GCC and Clang inline assembly; ELF64 executable format
- Bootloaders: the Limine boot protocol (base revisions, requests, memory map types, x86-64 entry state)
- Interrupts: IDT gates and CPU exceptions; 8259A PIC; local APIC and I/O APIC
- Memory: physical memory maps (PC low memory, E820, UEFI and Limine types)
- File systems: MBR and GPT partition tables; FAT32; ext2; USTAR (tar)
- Drivers and firmware: PCI configuration space; ATA PIO; PS/2 controller and scan code set 1; 8253/8254 PIT; 16550 UART; CMOS real-time clock; ACPI tables (RSDP, XSDT, MADT, FADT, MCFG, HPET)
- Lessons list the matching reference pages under Related, and each reference page links back to its lessons and build steps
- The Assembly and Drivers categories are renamed "Assembly and binaries" and "Drivers and firmware"

## 0.11.0

Build your own OS: Extra 2, a Unix-style shell, and Extra 3, bigger tools.

- Step 32 adds `||`, `;`, `<`, `2>` and `2>>`, and the `true` and `false` commands. Errors and questions are now separate streams, so `2>` catches errors but `rm -i` still asks on the screen
- Step 33 adds shell variables (`NAME=value`, `$NAME`, `${NAME}`, `$?`), `HOME`, `USER`, `PWD` and a `PS1` prompt, `set`, `export`, `unset` and `env`, and single quotes, double quotes and backslashes that decide where variables are filled in
- Step 34 opens file descriptors 0, 1 and 2 for user programs: their output goes through pipes and redirects, they read piped input or typed lines until Ctrl+D, exit codes reach `$?` (130 for Ctrl+C, 139 for a crash), and a `getenv` system call gives them the exported variables. New programs `upper` and `printenv`; `cat` reads standard input
- Step 35 adds `edit`, a full-screen text editor with keys like nano (save, quit with a question, cut and paste lines, find, Page Up and Page Down, sideways scrolling), and console functions to draw anywhere on the screen
- Step 36 adds symbolic links (fast and slow, as in ext2) and hard links, path resolution that follows links with a limit of 8, `ln`, `ln -s` and `readlink`, and `ls -l` arrows. `rm -r` and `find` do not follow links
- Step 37 adds `tar -cf`, `-tf` and `-xf` with `v`, in the ustar format, checked against GNU tar in both directions, refusing names with `..` and anything that would be written through a symbolic link, and reading GNU long names (`L` and `K` entries)
- Book pointers for the new steps on the Resources page

## 0.10.0

Build your own OS, a new "Extra features" area. Extra 1: A better terminal.

- The build guide lists optional extra parts under their own heading, labelled Extra 1, Extra 2 and so on
- Step 28 adds arrow keys, Home, End, Delete and Ctrl to the keyboard driver, a block cursor, a line editor with history, Tab completion and Ctrl+R search, Ctrl+C to stop a running program, and a table of shell commands with `help COMMAND`, `history` and `!N`
- Step 29 adds a working directory per process with `pwd` and `cd`, relative paths with `.`, `..` and `~`, the CMOS real-time clock with `date`, `whoami`, file modes, link counts and times in the VFS, `ls -alr` and `touch`
- Step 30 adds rename to the VFS and ext2, `cp -r`, `mv -v`, `rm -rif`, `rmdir`, `find -name -empty -delete` with wildcards, and `cat -n`, `head`, `tail`, `grep -in` and `less`
- The keyboard driver from step 28 on has a UK layout (`KEYBOARD_UK` in `keyboard.h`) and knows the extra key next to left Shift
- The "Learn more" box on build steps no longer shows list bullets and underlined descriptions
- Step 31 adds quotes, `&&`, `>` and `>>`, pipes, `*` and `?` wildcards, `{001..100}` ranges, input for `cat`, `head`, `tail`, `grep` and `less` from pipes or the keyboard, `wc`, `man` and `--help`

## 0.9.0

Build your own OS, part 8: Upgrade the file system.

- Step 24 adds a virtual file system: a `struct vfs_ops` table per driver, a mount table with longest-prefix matching, a lock around file operations, and the FAT32 driver moved behind it with reads at any offset
- Step 25 adds a second IDE disk (master and slave), a read-only ext2 driver (superblock, group descriptors, inodes, direct and indirect blocks, directories), a `root.img` built with `mke2fs -d`, ext2 mounted at `/` and FAT32 at `/fat`, and notes on ext3 and ext4
- Step 26 adds writing to ext2: block and inode allocation through the bitmaps, file growth through indirect blocks, directory entry split and merge, `save`, `append`, `mkdir` and `rm` commands, checked clean with `e2fsck`
- Step 27 adds `open`, `read`, `write_file`, `close` and `args` system calls with a per-process file table, writable-page checks on user buffers, and `cat` and `copy` user programs
- Code that changed between steps is now shown in full instead of described, and long files link to the example code on GitHub

## 0.8.0

Build your own OS, part 7: Run programs in user mode.

- Step 20 enters ring 3 with `iretq`, sets the TSS RSP0 to each thread's kernel stack on every switch, and ends a faulting user thread instead of panicking
- Step 21 adds system calls through an `int 0x80` gate with DPL 3 (`exit`, `write`, `sleep`, `getpid`, `uptime`), with page-by-page checks on user pointers
- Step 22 builds user programs in C (a small syscall library, `_start`, a linker script at 0x400000) onto the disk and adds an ELF loader and a `run` command
- Step 23 gives every process its own address space sharing a pre-created kernel half, switches CR3 on thread switches, frees address spaces when processes end, and adds `start` for background programs

## 0.7.0

Build your own OS, part 6: Run many tasks.

- Step 17 adds kernel threads with their own stacks, a `switch_context` routine in assembly, cooperative `thread_yield` and a `ps` command
- Step 18 makes the scheduler preemptive: round robin with 50 ms time slices from the timer interrupt, switching after the EOI, CPU time per thread, and a `spawn` command that runs a slow job in the background
- Step 19 adds sleeping and blocked states, a keyboard that blocks the shell instead of spinning, an idle thread that frees finished threads, spinlocks for the heap and `kprintf`, and a `race` demo that loses updates without a lock
- Step 16 explains the `heap.h` include needed for `kfree` in its own code block

## 0.6.0

Build your own OS, part 5: Store data.

- Step 14 scans the PCI bus through ports 0xCF8/0xCFC and adds an `lspci` shell command
- Step 15 attaches a 64 MiB disk on a PIIX3 IDE controller and adds an ATA PIO driver (IDENTIFY, 28-bit LBA read and write, cache flush) with `disk`, `sector` and `write` commands
- Step 16 builds a FAT32 image from a `disk/` folder with mkfs.fat and mtools, and adds a read-only FAT32 driver (BPB, cluster chains, 8.3 directory entries, paths) with `ls` and `cat`
- Step 11 now empties the keyboard controller before enabling interrupts, so a key pressed during boot can no longer leave IRQ 1 silent

## 0.5.0

Build your own OS, parts 3 and 4.

- Part 3, Manage memory: step 7 reads the memory map, step 8 adds a bitmap frame allocator, step 9 builds the kernel's own four-level page tables with per-section rights, step 10 adds a first-fit `kmalloc`/`kfree` heap
- Part 4, Talk to hardware: step 11 remaps the 8259 PIC and routes IRQs through the IDT (including setting the local APIC's LINT0 to ExtINT, which Limine masks), step 12 programs the PIT for a 100 Hz tick and `timer_sleep`, step 13 adds a PS/2 keyboard driver with a ring buffer and a small command shell
- Every step boot-tested in QEMU with BIOS and UEFI firmware; finished code in `examples/build-your-own-os/step-7` to `step-13`
- Further reading in books for every new step

## 0.4.0

Resources and further reading.

- New `/resources` page: the three textbooks (OSTEP, Silberschatz's Operating System Concepts 8th edition, Stallings's Internals and Design Principles 7th edition) with citations, our own descriptions, edition notes and links to the official book pages, plus free online references
- Lessons and build steps show a "Further reading in books" box with the matching chapters (data in `src/config/resources.ts`)
- Lessons extended with theory checked against the books: scheduler metrics and shortest-job-first (Scheduling), demand paging, copy-on-write, swapping and page replacement (Virtual memory manager), fork, exec and wait (Processes and threads), and the four conditions for deadlock (Multiprocessing)

## 0.3.0

Build your own OS.

- New `/build` section: a beginner-friendly, step-by-step guide to writing a small x86-64 kernel with Limine, Clang and NASM, steps 1 to 6 (tools, first boot, serial output and kprintf, framebuffer text console, GDT and TSS, IDT and exception handlers)
- Every code block is followed by an info panel explaining what it is for and why it is built that way, and every step links back to the lessons behind it
- Finished, tested code for each step in `examples/build-your-own-os`
- New MDX components: `CodeInfo`, `What`, `Why`, `LearnMore`, `Checkpoint`; code blocks can show a file name
- Validation now also checks links and `LearnMore` slugs inside document bodies
- Code is shown without programming ligatures, so `->` is not drawn as an arrow

## 0.2.0

The full learning path.

- 25 new lessons, completing all eight stages: development environment (4), Booting with Limine, kernel fundamentals (3), memory management (3), hardware interaction (5), OS features (5) and advanced systems (4)
- Code examples checked against the current Limine protocol (base revision 6)
- 14 new glossary terms, and glossary links pointed at the lessons that explain each term
- End-to-end tests no longer depend on the number of lessons

## 0.1.0

First release: the MVP.

- React 19, TypeScript, Vite, Tailwind CSS 4 and React Router project
- MDX content engine with validated frontmatter, generated content index and lazy-loaded articles
- Documentation layout: collapsible sidebar, table of contents with reading progress, previous and next links
- Learning path with eight stages and progress saved in the browser
- Reference library, glossary, and full-text search with a command palette
- Interactive diagrams and Mermaid diagrams
- Six lessons and two reference pages
- Unit tests (Vitest) and end-to-end tests (Playwright)
