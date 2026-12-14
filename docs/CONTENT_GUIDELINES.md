# Content guidelines

How to write lessons and reference pages so every page feels familiar.

## Lessons vs reference

| | Lesson (`src/content/tutorials/<stage>/`) | Reference (`src/content/reference/<category>/`) |
| --- | --- | --- |
| Answers | Why? What is it for? | Exactly how is it laid out? |
| Reader | Meeting the idea for the first time | Implementing it now |
| Style | Plain language, analogies, diagrams, small examples | Tables, bit layouts, exact values |
| Must | Define every term before using it | Name the architecture; cite primary sources |

Lessons link to reference pages for the details; reference pages link back to the lesson for the concept.

## Frontmatter

```yaml
---
title: CPU fundamentals                 # sentence case
description: One sentence on what the reader will learn.
type: tutorial                          # tutorial | reference (must match the folder)
difficulty: beginner                    # beginner | intermediate | advanced | expert
category: foundations                   # a stage id (lessons) or reference category id, see src/config/curriculum.ts
order: 3                                # position within the stage or category
estimatedTime: 12                       # minutes
architecture: generic                   # generic | x86 | x86-64 | arm64 | riscv
origin: original                        # original | adapted (independently rewritten from the cited sources)
prerequisites: [computer-architecture]  # slugs; shown as "Before you start"
related: [memory-fundamentals]          # slugs; shown as "Related"
sources:                                # https only
  - title: OSDev Wiki – CPU Registers x86-64
    url: https://wiki.osdev.org/CPU_Registers_x86-64
---
```

`npm run validate` checks all of this, including that every linked slug exists.

## Lesson structure

Use these headings, in this order, so readers always know where they are:

1. `<LearningObjectives>`: three or four things the reader will be able to do.
2. `## What is …?`: the idea in plain English, before any jargon.
3. `## How does it work?`: the mechanism, with a diagram.
4. Important terminology: `<Terminology ids={[...]} />` or `<Term>` on first use.
5. A `<PracticalExample>`: a concrete walk-through or the smallest code that works.
6. `<Callout type="remember">`: the one sentence to keep.
7. `## What have we learned?` with `<Summary>`, ending with a link to the next lesson.

## Components available in MDX

No imports needed.

| Component | Use |
| --- | --- |
| `<Term id="register">registers</Term>` | First use of a technical word. Shows the glossary definition on hover. The id must exist in `glossaryData.ts` |
| `<Terminology ids={['alu', 'register']} />` | A block of definitions |
| `<Callout type="note \| tip \| warning \| danger \| remember" title="...">` | Asides. Use `remember` once per lesson |
| `<Diagram chart={`flowchart LR ...`} caption="..." />` | A Mermaid diagram |
| `<Steps>` | Numbered process; each paragraph inside is one step |
| `<LearningObjectives>`, `<PracticalExample title="...">`, `<Summary>` | Lesson structure blocks |
| `<CodeInfo>` with `<What>` and `<Why>` inside | Build guide: the explanation panel directly under a code block (what the code is for, why it is written that way) |
| `<LearnMore slugs={['gdt-and-tss']} title="..." />` | Build guide: cards linking to the lessons that explain an idea. Slugs are checked by `npm run validate` |
| `<Checkpoint>` | Build guide: what the reader should see when the step works |
| `<ComputingStack />`, `<FetchDecodeExecute />`, `<MemoryHierarchy />`, `<AddressTranslation />` | Interactive diagrams |

Fenced code blocks are highlighted automatically; always give a language (`c`, `nasm`, `asm`, `bash`, `makefile`, `text`). Add `title="src/main.c"` after the language to show a file name instead of the language.

## Further reading from books

`src/config/resources.ts` maps page slugs to book chapters, and each page shows them in a "Further reading in books" box. When you add a lesson, add its chapters there (a unit test checks the slugs). Cite chapters by number and title for fixed editions, and by title only for OSTEP, whose online version renumbers chapters. Use the books to check facts and as pointers for readers; never copy their text or figures.

## Build guide steps

Steps live in `src/content/build/` with `type: guide`, a `category` from `buildParts` in `src/config/curriculum.ts`, and `order` equal to the step number. Titles start with "Step N:". Each step:

- opens with `<LearningObjectives title="In this step you will">`;
- shows every file in full, or names exactly where a change goes, with the file name as the code block title;
- follows every code block with a `<CodeInfo>` that has a `<What>` and a `<Why>`;
- links each new idea back to its lesson with `<LearnMore>` or a plain link;
- ends with a `<Checkpoint>` (the exact output to expect), an "If something goes wrong" callout and a `<Summary>`.

All code in the guide must be built and booted before it is published. The same code is kept in `examples/build-your-own-os/step-N`; change both together.

## Writing style

- Short sentences. One idea per paragraph.
- Explain a term before using it, or mark it with `<Term>`.
- Prefer concrete examples and numbers over abstractions.
- Say which architecture an example is for. Universal ideas stay architecture-neutral.
- Never trade accuracy for simplicity. If something is simplified, say what is left out.
- Rough or typical figures carry "about" or "typical", and say they vary.
- Write in MDX-safe text: avoid a bare `<` or `{` in prose (use code spans).

## Sources and licensing

- Every page lists the references it was checked against in `sources`.
- Write explanations independently. Do not paste text from the OSDev Wiki or elsewhere. OSDev Wiki content added since June 2011 is CC0, but older material can have mixed licensing, so verify before reproducing anything verbatim.
- Mark pages that closely follow one source as `origin: adapted`.
