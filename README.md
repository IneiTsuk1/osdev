# OSDev Learn

**Understand how computers work. Build your own operating system.**

A learning and reference platform for operating system development, from first principles to advanced kernel engineering. It pairs a structured, beginner-friendly learning path with precise technical reference pages, and cross-links the two. Technical details are checked against the [OSDev Wiki](https://wiki.osdev.org/) and vendor manuals, and every page cites its sources.

## Features

- **Learning path** in eight stages, from foundations to advanced systems, with a milestone per stage
- **Build your own OS**: a hands-on, step-by-step guide to writing a small x86-64 kernel, with an explanation under every code block and links back to the lessons; finished code for each step is in `examples/build-your-own-os`
- **Resources**: recommended textbooks with chapter-level "further reading" on every lesson
- **Technical reference** organised by topic and marked by architecture (x86, x86-64, ARM64, RISC-V)
- **MDX content**: lessons are Markdown files with embedded interactive components
- Interactive diagrams (fetch-decode-execute CPU model, computing stack, memory hierarchy, x86-64 address splitter) and Mermaid diagrams
- Build-time syntax highlighting with Shiki, light and dark
- Full-text search (Fuse.js) with a `Ctrl/Cmd + K` palette, and a glossary with hover definitions
- Reading progress and completed lessons, saved in the browser
- Dark and light themes, responsive layout, keyboard accessible

## Getting started

Requires Node.js 22 or newer.

```bash
npm install
npm run dev          # http://localhost:5173
```

| Command | What it does |
| --- | --- |
| `npm run dev` | Start the development server |
| `npm run build` | Validate content, type-check and build to `dist/` |
| `npm run build:preview` | Build with hash routing to `dist-preview/`, which works from any static folder |
| `npm run preview` | Serve the production build |
| `npm run validate` | Check every document's frontmatter and cross-links |
| `npm test` | Unit tests (Vitest) |
| `npm run test:e2e` | End-to-end tests (Playwright, desktop and mobile) |
| `npm run lint` | Lint with oxlint |

For end-to-end tests, run `npx playwright install chromium` once, or point `PLAYWRIGHT_CHROME` at an installed Chrome.

## Writing content

Lessons live in `src/content/tutorials/<stage>/`, build guide steps in `src/content/build/` and reference pages in `src/content/reference/<category>/`. A new `.mdx` file with valid frontmatter appears in navigation, search and the learning path automatically. Read [docs/CONTENT_GUIDELINES.md](docs/CONTENT_GUIDELINES.md) first.

## Documentation

- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md): how the app and content engine fit together
- [docs/CONTENT_GUIDELINES.md](docs/CONTENT_GUIDELINES.md): how to write lessons and reference pages
- [docs/DESIGN_SYSTEM.md](docs/DESIGN_SYSTEM.md): tokens, typography and components
- [guideline_development.md](guideline_development.md): coding conventions
- [ROADMAP.md](ROADMAP.md) and [CHANGELOG.md](CHANGELOG.md)
- [BUGS.md](BUGS.md): known bugs in the build guide, with steps to reproduce

## Deployment

`npm run build` produces a static site in `dist/`. Because it uses browser routing, configure the host to serve `index.html` for unknown paths (a single-page-app fallback). On hosts without that option, use `npm run build:preview` instead.

## Content and licensing

Pages are either original or independently rewritten from cited references; we link to the OSDev Wiki rather than copying it. OSDev Wiki content added since June 2011 is CC0, while older material can have mixed licensing, so check a source's terms before reproducing any of it. This project is independent and not affiliated with the OSDev Wiki.
