import { describe, expect, it } from 'vitest'
import { bodyLinks, buildIndex, extractHeadings, extractText, parseFrontmatter } from '@/lib/content-schema'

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
    expect(() => parseFrontmatter(base, 'reference/cpu/a.mdx')).toThrow(/must have type "reference"/)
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

describe('build guide documents', () => {
  const step = { ...base, type: 'guide', category: 'first-boot' }

  it('accepts a guide under build/', () => {
    expect(parseFrontmatter(step, 'build/a.mdx').type).toBe('guide')
  })

  it('rejects a tutorial stored under build/ and a guide under tutorials/', () => {
    expect(() => parseFrontmatter({ ...step, type: 'tutorial' }, 'build/a.mdx')).toThrow(/type "guide"/)
    expect(() => parseFrontmatter(step, 'tutorials/a.mdx')).toThrow(/type "tutorial"/)
  })

  it('finds links in the body and reports missing targets', () => {
    const body = "See [the GDT](/learn/gdt-and-tss) and\n<LearnMore slugs={['nowhere']} />\n```c\n[x](/learn/in-code)\n```"
    expect(bodyLinks(body).map((l) => l.slug)).toEqual(['gdt-and-tss', 'nowhere'])
    const doc = { file: 'build/a.mdx', data: step, body: "<LearnMore slugs={['nowhere']} />" }
    expect(() => buildIndex([doc])).toThrow(/<LearnMore> points to unknown document "nowhere"/)
  })
})
