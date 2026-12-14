import { describe, expect, it } from 'vitest'
import { createSearch } from '@/features/search/searchEngine'
import type { ContentEntry } from '@/types/content'

const entry = (slug: string, title: string, text: string): ContentEntry => ({
  slug,
  title,
  text,
  description: '',
  section: 'learn',
  file: `tutorials/foundations/${slug}.mdx`,
  headings: [{ depth: 2, text: `About ${title}`, id: `about-${slug}` }],
  type: 'tutorial',
  difficulty: 'beginner',
  category: 'foundations',
  estimatedTime: 5,
  order: 1,
  architecture: 'generic',
  origin: 'original',
  prerequisites: [],
  related: [],
  sources: [],
})

describe('search', () => {
  const search = createSearch([entry('cpu', 'CPU fundamentals', 'registers and the ALU'), entry('boot', 'The boot process', 'firmware and bootloaders')])

  it('ranks title matches first', () => {
    const r = search('boot')
    expect(r[0]).toMatchObject({ kind: 'document', entry: { slug: 'boot' } })
  })

  it('includes glossary terms', () => {
    expect(search('register').some((r) => r.kind === 'term')).toBe(true)
  })

  it('ignores one-character queries', () => {
    expect(search('a')).toEqual([])
  })
})
