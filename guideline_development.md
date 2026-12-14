# Development guidelines

Rules for working on this codebase. Read [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the big picture.

## Architectural rules

1. **Content is separate from application code.** Lessons and reference pages are MDX files under `src/content/`. Never put article text in TSX.
2. **Components are reusable.** Before writing a new UI piece, check `src/components/`. Do not create a second implementation of something that exists.
3. **TypeScript throughout.** `strict` is on. No `any`; define interfaces for application data in `src/types/`.
4. **No backend.** The site is static. Preferences and progress live in `localStorage` via `src/lib/storage.ts`, which never throws.
5. **Mobile first.** Every page must work at 360 px wide.
6. **Architecture-specific content is marked.** Use the `architecture` frontmatter field; keep universal concepts separate from x86-64, ARM64 and RISC-V details.
7. **Technical accuracy comes first.** A simplification must never be wrong. Cite sources in frontmatter.

## Code conventions

- Import app code through the `@/` alias (`@/components/...`). Files read by the build plugin (`src/lib/content-schema.ts`, `src/config/curriculum.ts`, `src/types/content.ts`) use relative imports only.
- Feature code lives in `src/features/<feature>/`; shared UI in `src/components/`.
- Style with Tailwind utilities that use the design tokens (`bg-surface`, `text-muted`, `border-line`, `text-accent`). Do not hard-code colours; add a token in `src/styles/theme.css` if needed.
- Icons come from `lucide-react`.
- Interactive elements need visible focus, an accessible name, and a target of at least 40 px.

## Before you push

```bash
npm run validate && npm run typecheck && npm test && npm run test:e2e
```
