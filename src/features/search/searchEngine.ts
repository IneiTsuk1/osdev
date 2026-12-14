import Fuse, { type IFuseOptions } from 'fuse.js'
import { glossary } from '@/features/glossary/glossaryData'
import type { ContentEntry } from '@/types/content'

export type SearchResult =
  | { kind: 'document'; entry: ContentEntry; heading?: { text: string; id: string }; score: number }
  | { kind: 'term'; term: string; id: string; definition: string; score: number }

interface Doc {
  entry: ContentEntry
  title: string
  description: string
  headings: string[]
  text: string
}

const docOptions: IFuseOptions<Doc> = {
  includeScore: true,
  ignoreLocation: true,
  threshold: 0.35,
  minMatchCharLength: 2,
  keys: [
    { name: 'title', weight: 4 },
    { name: 'description', weight: 2 },
    { name: 'headings', weight: 2 },
    { name: 'text', weight: 1 },
  ],
}

/** Client-side search over the content index and glossary. */
export function createSearch(entries: ContentEntry[]) {
  const docs = new Fuse<Doc>(
    entries.map((entry) => ({
      entry,
      title: entry.title,
      description: entry.description,
      headings: entry.headings.map((h) => h.text),
      text: entry.text,
    })),
    docOptions,
  )
  const terms = new Fuse(glossary, {
    includeScore: true,
    ignoreLocation: true,
    threshold: 0.3,
    keys: [
      { name: 'term', weight: 3 },
      { name: 'aliases', weight: 2 },
      { name: 'definition', weight: 0.5 },
    ],
  })

  return function search(query: string, limit = 12): SearchResult[] {
    const q = query.trim()
    if (q.length < 2) return []
    const lower = q.toLowerCase()
    const docResults: SearchResult[] = docs.search(q, { limit }).map((r) => ({
      kind: 'document',
      entry: r.item.entry,
      heading: r.item.entry.headings.find((h) => h.text.toLowerCase().includes(lower)),
      score: r.score ?? 1,
    }))
    const termResults: SearchResult[] = terms.search(q, { limit: 4 }).map((r) => ({
      kind: 'term',
      term: r.item.term,
      id: r.item.id,
      definition: r.item.definition,
      score: (r.score ?? 1) + 0.05,
    }))
    return [...docResults, ...termResults].sort((a, b) => a.score - b.score).slice(0, limit)
  }
}
