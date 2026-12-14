# Design system

The visual direction is modern developer documentation: calm, high-contrast reading, one blue accent, generous spacing.

## Colour tokens

Defined in `src/styles/theme.css` and exposed to Tailwind as colours (`bg-surface`, `text-muted`, and so on). Never hard-code a colour in a component.

| Token | Light | Dark | Use |
| --- | --- | --- | --- |
| `bg` | `#ffffff` | `#0d0f14` | Page background |
| `surface` | `#f6f7f9` | `#151820` | Panels, code blocks, inputs |
| `surface-2` | `#eef0f4` | `#1c2029` | Inline code, hover, skeletons |
| `line` | `#e3e6ec` | `#262b36` | Borders and dividers |
| `fg` | `#0f1729` | `#e7eaf0` | Body text |
| `muted` | `#586174` | `#98a2b3` | Secondary text |
| `accent` | `#2563eb` | `#60a5fa` | Links, active states, primary buttons |
| `note`, `tip`, `warn`, `danger` | | | Callouts |
| `beginner` … `expert` | | | Difficulty dots |

The theme is set by `data-theme="light|dark"` on `<html>`. Tailwind's `dark:` variant follows that attribute.

## Typography

- **Sans:** Inter (variable), self-hosted through `@fontsource-variable/inter`.
- **Mono:** JetBrains Mono (variable) for code, addresses and registers.
- Article body: 17 px, line height 1.75, at most about 72 characters per line (`.article` in `src/styles/typography.css`).
- Headings: semibold, slightly tight letter spacing. Page titles 36–42 px; `h2` 26 px; `h3` 19 px.

## Layout

- **Header** (64 px, sticky): logo, main navigation, search (`Ctrl/Cmd + K` or `/`), theme toggle, GitHub.
- **Left:** collapsible sidebar, 256 px, from 1024 px wide. Below that it opens as a drawer from the menu button.
- **Centre:** article.
- **Right:** "On this page" and reading progress, from 1280 px wide.
- **Mobile:** single column; main navigation as a scrollable row under the header.

## Components

| Component | File |
| --- | --- |
| Badge, DifficultyBadge | `src/components/ui/Badge.tsx` |
| Callout | `src/components/ui/Callout.tsx` |
| CodeBlock (frame, language, copy) | `src/components/ui/CodeBlock.tsx` |
| ThemeToggle, Kbd | `src/components/ui/` |
| ArticleHeader, TableOfContents, ReadingProgress, ArticleNavigation, RelatedArticles, SourceReferences | `src/components/documentation/` |
| Diagram (Mermaid), Term, LearningObjectives, PracticalExample, Steps, Terminology, Summary | `src/components/mdx/` |
| Interactive diagrams | `src/components/diagrams/` |

## Accessibility

- Visible focus ring (`accent`) on every interactive element.
- Interactive targets at least 40 px.
- Colour is never the only signal: completed lessons show an icon with a label; difficulty shows text.
- Motion respects `prefers-reduced-motion`.
- Search is a native `<dialog>`, so focus is trapped and `Esc` closes it.
