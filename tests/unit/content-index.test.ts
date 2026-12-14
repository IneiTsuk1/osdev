import { readContent } from '../../plugins/content-index'
import { describe, expect, it } from 'vitest'
import { stages } from '@/config/curriculum'
import { getTerm } from '@/features/glossary/glossaryData'
import { glossary } from '@/features/glossary/glossaryData'
import { allEntries, getEntry, learningPath, neighbours } from '@/lib/content'

describe('real content', () => {
  it('has lessons in learning-path order', () => {
    const order = learningPath.map((e) => stages.findIndex((s) => s.id === e.category))
    expect(order).toEqual([...order].sort((a, b) => a - b))
    expect(learningPath[0].slug).toBe('getting-started')
  })

  it('links each lesson to the next', () => {
    expect(neighbours(learningPath[0]).next?.slug).toBe(learningPath[1].slug)
  })

  it('glossary links point at real pages and ids are unique', () => {
    for (const t of glossary) if (t.learnMore) expect(getEntry(t.learnMore), t.id).toBeDefined()
    expect(new Set(glossary.map((t) => t.id)).size).toBe(glossary.length)
  })

  it('every <Term id> used in content exists in the glossary', () => {
    const files = readContent(process.cwd()).map((d) => d.body)
    const ids = files.flatMap((src) => [...src.matchAll(/<Term id="([^"]+)"/g)].map((m) => m[1]))
    const listIds = files.flatMap((src) => [...src.matchAll(/<Terminology ids=\{\[([^\]]+)\]\}/g)].flatMap((m) => m[1].match(/[\w-]+/g) ?? []))
    for (const id of [...ids, ...listIds]) expect(getTerm(id), id).toBeDefined()
    expect(allEntries.length).toBeGreaterThan(0)
  })
})
