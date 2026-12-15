# Roadmap

Status as of the first release (v0.1.0). Ticked items are done.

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
- [ ] Reference pages for every category

## Phase 6: Polish and release
- [x] Mobile layout
- [x] Unit and end-to-end tests
- [ ] Accessibility audit (axe) in CI
- [ ] Split the main bundle further (currently about 150 kB gzipped)
- [ ] SEO: prerender pages to static HTML
- [ ] Continuous integration and deployment

## Content backlog

The whole learning path is written: 31 lessons across all eight stages, from Getting started to Graphics. Reference: Multiboot2, x86-64 paging.

Build your own OS: steps 1 to 27 written and tested in eight main parts (boot, CPU setup, memory, hardware, storage, threads and scheduling, user mode and processes, file systems with ext2), plus an "Extra features" area. Extra 1, a better terminal, is steps 28 to 31 (line editor, working directory, file and text commands, pipes and redirection). Ideas for Part 9: standard input and output as file descriptors (so user programs work in pipes), fork/exec-style process creation, the syscall instruction, a block cache. Ideas for more extras: `||`, `;`, `<` and `2>` in the shell, variables, a full-screen text editor, symbolic links, tar.

Next, in order:
1. Reference pages for each category (GDT/IDT layouts, APIC registers, PCI configuration space, ELF, USTAR, FAT32, ext2), so lessons can link to exact tables
2. Architecture branches: ARM64 and RISC-V versions of the x86-64 lessons (boot, interrupts, paging, timers)
3. Exercises and "check yourself" questions at the end of each lesson
4. A companion example kernel repository that follows the lessons step by step
