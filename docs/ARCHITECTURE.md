# Architecture

A static, frontend-only React application with a separate content layer. No backend: progress and preferences are stored in the browser.

```
React application      routing · layouts · theme · global UI         src/app, src/components/layout
Learning system        learning path · lessons · progress            src/features/learning, ProgressProvider
Reference system       reference library · categories                src/features/reference
Search and glossary    Fuse.js index · glossary · Term tooltips      src/features/search, src/features/glossary
Documentation engine   MDX compile · metadata · validation · index   vite.config.ts, plugins/, src/lib/content*.ts
Content                MDX documents                                 src/content
```

## Folder structure

```
plugins/content-index.ts      Vite plugin: reads src/content, validates, exposes virtual:content-index
scripts/validate-content.ts   CLI wrapper around the same validation (npm run validate)
src/
  app/                        App.tsx, router.tsx, providers (theme, progress), NotFound
  components/
    layout/                   Header, Sidebar, Footer, RootLayout, DocumentationLayout
    documentation/            DocumentPage, ArticleHeader, TableOfContents, ReadingProgress, ArticleNavigation, ...
    ui/                       Badge, Callout, CodeBlock, Kbd, ThemeToggle
    mdx/                      Components available inside MDX (index.tsx is the map)
    diagrams/                 Interactive React diagrams used from MDX
  config/                     site.ts (name, links), curriculum.ts (stages, reference categories)
  content/
    tutorials/<stage>/*.mdx   Lessons (section "learn")
    reference/<category>/*.mdx Reference pages (section "reference")
  features/                   home, learning, reference, search, glossary, about
  hooks/, lib/, styles/, types/
tests/unit, tests/e2e
```

## Routes

| Path | Page |
| --- | --- |
| `/` | Home |
| `/learn` | Learning path overview |
| `/learn/:slug` | Lesson |
| `/build` | Build your own OS: overview of parts and steps |
| `/build/:slug` | Build step |
| `/reference` | Reference library |
| `/reference/:slug` | Reference page |
| `/resources` | Books and online references (`src/config/resources.ts`) |
| `/glossary` | Glossary (`/glossary#id` jumps to a term) |
| `/search?q=` | Search results |
| `/about` | About |

A document's slug is its file name, and must be unique across the whole site. Its section comes from its folder.

## How content becomes a page

1. **Build time, metadata.** `plugins/content-index.ts` reads every `.mdx` file with gray-matter, validates the frontmatter with `src/lib/content-schema.ts`, extracts headings (with the same ids `rehype-slug` produces) and plain text, cross-checks `prerequisites` and `related` links, and exports the result as the virtual module `virtual:content-index`. Invalid content fails the build with a list of every problem.
2. **Build time, compilation.** `@mdx-js/rollup` compiles each file to a React component, with remark-gfm (tables), rehype-slug (heading ids) and `@shikijs/rehype` (syntax highlighting in both themes, so no highlighter ships to the browser).
3. **Run time.** `src/lib/content.ts` imports the index for navigation, search and progression, and uses `import.meta.glob` to load each article's compiled module only when it is opened. `DocumentPage` renders it inside an `MDXProvider` that supplies the components in `src/components/mdx/index.tsx`.

Mermaid is loaded with a dynamic import inside `<Diagram>`, so only pages with diagrams download it.

## State

| State | Where | Persisted |
| --- | --- | --- |
| Theme (light, dark, system) | `ThemeProvider` | `localStorage["osdev:theme"]`; an inline script in `index.html` applies it before first paint |
| Completed lessons, last visited | `ProgressProvider` | `localStorage["osdev:progress"]` |
| Search query | `/search?q=` URL | URL |

## Routing modes

`createBrowserRouter` gives clean URLs and needs a single-page-app fallback on the host. Setting `VITE_ROUTER=hash` (used by `npm run build:preview`) switches to `createHashRouter` with relative asset paths, so the build runs from any static folder.

## Testing

- **Unit (Vitest, jsdom):** content validation, heading and text extraction, search ranking, and checks on the real content (path order, glossary links, every `<Term id>` exists).
- **End-to-end (Playwright):** home to lesson navigation, MDX and diagram rendering, the interactive CPU model, search, theme persistence and progress, on desktop and mobile viewports.

## Future: backend

The MVP deliberately has none. Add one only for accounts, cloud-synced progress, notes or community contributions.
