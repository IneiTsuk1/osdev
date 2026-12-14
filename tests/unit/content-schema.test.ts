import { describe, expect, it } from 'vitest'
import { buildIndex, extractHeadings, extractText, parseFrontmatter } from '@/lib/content-schema'

const base = {
  title: 'A lesson',
  description: 'About something.',
  type: 'tutorial',
  difficulty: 'beginner',
  category: 'foundations',
  estimatedTime: 5,
}

describe('parseFrontmatter', () => {
  it('fills defaults for optional fields', () => {
    const fm = parseFrontmatter(base, 'tutorials/foundations/a.mdx')
    expect(fm.architecture).toBe('generic')
    expect(fm.origin).toBe('original')
    expect(fm.prerequisites).toEqual([])
  })

  it('rejects unknown categories and difficulties', () => {
    expect(() => parseFrontmatter({ ...base, category: 'nope' }, 'tutorials/x/a.mdx')).toThrow(/unknown category/)
    expect(() => parseFrontmatter({ ...base, difficulty: 'easy' }, 'tutorials/x/a.mdx')).toThrow(/difficulty/)
  })

  it('rejects a tutorial stored under reference/', () => {
    expect(() => parseFrontmatter(base, 'reference/cpu/a.mdx')).toThrow(/tutorials belong/)
  })

  it('requires https sources', () => {
    expect(() => parseFrontmatter({ ...base, sources: [{ title: 'x', url: 'http://a' }] }, 'tutorials/f/a.mdx')).toThrow(/https/)
  })
})

describe('extractHeadings', () => {
  it('returns h2 and h3 with rehype-slug compatible ids and ignores code', () => {
    const body = '# Title\n## What is a CPU?\n```c\n## not a heading\n```\n### The `stack`\n## What is a CPU?'
    expect(extractHeadings(body)).toEqual([
      { depth: 2, text: 'What is a CPU?', id: 'what-is-a-cpu' },
      { depth: 3, text: 'The stack', id: 'the-stack' },
      { depth: 2, text: 'What is a CPU?', id: 'what-is-a-cpu-1' },
    ])
  })
})

describe('extractText', () => {
  it('drops JSX tags, code and markdown syntax', () => {
    expect(extractText('<Callout type="tip">Use **QEMU**</Callout>\n```\ncode\n```\n[link](/x)')).toBe('Use QEMU link')
  })
})

describe('buildIndex', () => {
  it('reports broken links and duplicate slugs together', () => {
    const doc = (file: string, extra = {}) => ({ file, data: { ...base, ...extra }, body: '' })
    expect(() =>
      buildIndex([doc('tutorials/foundations/a.mdx', { related: ['missing'] }), doc('tutorials/boot-process/a.mdx', { category: 'boot-process' })]),
    ).toThrow(/already used[\s\S]*unknown document "missing"/)
  })
})
