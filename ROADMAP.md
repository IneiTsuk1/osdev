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

MVP lessons written: Getting started, Computer architecture, CPU fundamentals, Memory fundamentals, The boot process, Introduction to kernels. Reference: Multiboot2, x86-64 paging.

Next, in order:
1. Development environment: cross-compiler, linker scripts, QEMU and GDB
2. Kernel fundamentals: descriptor tables, interrupts and exceptions, basic output
3. Memory management: physical frame allocator, paging in practice, kernel heap
4. Architecture branches: ARM64 and RISC-V equivalents of the x86-64 pages
