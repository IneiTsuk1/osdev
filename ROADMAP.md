# Roadmap

Status as of v0.16.0. Ticked items are done.

## Phase 1: Foundation
- [x] Initialise React + TypeScript + Vite
- [x] Configure Tailwind CSS
- [x] Establish folder structure
- [x] Configure React Router
- [x] Create design tokens
- [x] Implement theme support

## Phase 2: Website interface
- [x] Homepage
- [x] Header and navigation
- [x] Responsive documentation layout
- [x] Sidebar navigation
- [x] Article layout
- [x] Table of contents

## Phase 3: Documentation engine
- [x] MDX integration
- [x] Article metadata
- [x] Documentation renderer
- [x] Code highlighting (Shiki, build time)
- [x] Technical diagrams (Mermaid, plus custom interactive diagrams)
- [x] Content validation (`npm run validate`, also runs in every build)

## Phase 4: Learning platform
- [x] Learning paths (eight stages)
- [x] Difficulty levels
- [x] Prerequisite display
- [x] Lesson progression (previous and next)
- [x] Related content
- [x] Progress persistence (localStorage)
- [ ] Prerequisite tracking: warn when prerequisites are not completed
- [ ] Exercises and "check yourself" questions as a component

## Phase 5: Reference and search
- [x] Reference library structure
- [x] Glossary with hover definitions
- [x] Full-text search
- [x] External source references
- [x] Cross-referencing between lessons and reference
- [x] Reference pages for every category

## Phase 6: Polish and release
- [x] Mobile layout
- [x] Unit and end-to-end tests
- [ ] Accessibility audit (axe) in CI
- [ ] Split the main bundle further (currently about 150 kB gzipped)
- [ ] SEO: prerender pages to static HTML
- [ ] Continuous integration and deployment

## Content backlog

The whole learning path is written: 31 lessons across all eight stages, from Getting started to Graphics. Reference: 23 pages across all seven categories (CPU, assembly and binaries, bootloaders, interrupts, memory, file systems, drivers and firmware), each linked to its lessons and build steps.

Build your own OS: steps 1 to 21 written and tested in eight main parts (boot, CPU setup, memory, hardware, storage, threads and scheduling, user mode and processes, file systems with ext2), plus an "Extra features" area. Extra 1, a better terminal, is steps 22 to 25 (line editor, working directory, file and text commands, pipes and redirection). Extra 2, a Unix-style shell, is steps 26 to 28 (`||`, `;`, `<`, `2>`, variables and the environment, standard input and output for user programs). Extra 3, bigger tools, is steps 29 to 31 (a full-screen editor, symbolic and hard links, tar). An "Advanced" area follows the extras. Advanced 1, use every CPU, is steps 32 to 38 (waking the APs through Limine, per-CPU data through GS and `swapgs`, a local APIC timer on every CPU and IPIs, an SMP scheduler with a lock handed across the context switch and a console scrollback, per-CPU run queues with load balancing, a mutex for the file system, I/O APIC routing, and TLB shootdowns with a shrinking heap). Advanced 2, protect the kernel, is steps 39 to 41 (SMEP and SMAP with copy_from_user, guard pages under kernel stacks, a stack canary per thread from RDRAND, and a random user stack). Advanced 3, scale to many CPUs, is steps 42 to 45 (MSI with QEMU's edu device, MSI-X with one e1000e queue per CPU, an irqbalance thread, global pages and PCIDs with batched, lazy user TLB flushes, and NMIs, debug exceptions and machine checks with paranoid entries, safe returns inside NMI handlers, and FSGSBASE). QEMU's TCG cannot emulate PCIDs or INVLPGB; the PCID path was checked in Bochs. Advanced 4, talk to the network, is steps 46 to 51 (an e1000e driver with DMA rings and a net thread, Ethernet and ARP with expiring entries and a queue for frames that wait for an answer, IPv4 with ICMP ping in both directions, UDP with a DHCP client, ICMP port unreachable, DNS lookups and an echo service reachable from the host through `hostfwd`, a small TCP with a web server, then a TCP with a sliding window, congestion control, RTT-based timeouts, out-of-order segments, Nagle, delayed ACKs, TIME_WAIT and client connections, and finally sockets as system calls, with the web server, a web client and a DNS resolver as user programs). Advanced 5, draw graphics and windows, is steps 52 to 56 (a drawing library with clipping and a back buffer, presented whole or by dirty rectangles; the PS/2 mouse on IRQ 12 with a software pointer; BMP pictures with alpha blending and scaling; a compositor with damage tracking, draggable windows and the shell in a terminal window; and window, draw and event system calls for user programs, with mouse capture). Ideas for graphics: write-combining for the framebuffer through the PAT, shared memory between programs and the compositor instead of copying, waiting for events instead of 10 ms polling, PSF fonts, resizing and keyboard focus apart from stacking, a USB HID mouse, the scroll wheel (IntelliMouse), a virtio-gpu or Bochs display driver with page flipping. Ideas for the network: `poll` or `epoll` so one program serves many connections, wait queues instead of 10 ms polling, SACK, window scaling and timestamps, CUBIC, IPv6, Unix sockets, raw ICMP sockets so `ping` becomes a program, DHCP as a user program that renews its lease, virtio-net as a second driver. Ideas for more advanced parts: the `syscall` instruction, position-independent programs so code moves too, KASLR, W^X checks for program segments, spectre-style mitigations, page table isolation with INVPCID, receive-side scaling and NAPI polling (the step 46 driver is a start), topology-aware irqbalance with managed interrupts, and FRED event delivery (not in QEMU 8.2). Ideas for Part 9: fork/exec-style process creation, the syscall instruction, a block cache, real pipes between programs running at the same time. Ideas for more extras: the editor as a user program (needs system calls for drawing and raw keys), `NAME=value command`, shell scripts with `if` and `for`, `tar` with gzip, `tar -c` writing GNU long-name entries.

Next, in order:
1. More reference pages: AHCI, NVMe, HPET registers, xHCI, virtio, the syscall/sysret fast path, ARM64 and RISC-V equivalents
2. Architecture branches: ARM64 and RISC-V versions of the x86-64 lessons (boot, interrupts, paging, timers)
3. Exercises and "check yourself" questions at the end of each lesson
