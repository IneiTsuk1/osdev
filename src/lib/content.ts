import type { ComponentType } from 'react'
import entries from 'virtual:content-index'
import { buildParts, referenceCategories, stages } from '@/config/curriculum'
import type { ContentEntry, Section } from '@/types/content'

export const allEntries: ContentEntry[] = entries

const bySlug = new Map(allEntries.map((e) => [e.slug, e]))

export function getEntry(slug: string | undefined): ContentEntry | undefined {
  return slug ? bySlug.get(slug) : undefined
}

export function entriesIn(section: Section): ContentEntry[] {
  return allEntries.filter((e) => e.section === section)
}

/** Lessons in learning-path order: by stage, then by `order`. */
export const learningPath: ContentEntry[] = stages.flatMap((s) =>
  entriesIn('learn')
    .filter((e) => e.category === s.id)
    .sort((a, b) => a.order - b.order),
)

export function lessonsInStage(stageId: string): ContentEntry[] {
  return learningPath.filter((e) => e.category === stageId)
}

export function referenceIn(categoryId: string): ContentEntry[] {
  return entriesIn('reference')
    .filter((e) => e.category === categoryId)
    .sort((a, b) => a.order - b.order)
}

/** Build steps in order: by part, then by `order` (the step number). */
export const buildSteps: ContentEntry[] = buildParts.flatMap((p) =>
  entriesIn('build')
    .filter((e) => e.category === p.id)
    .sort((a, b) => a.order - b.order),
)

export function stepsInPart(partId: string): ContentEntry[] {
  return buildSteps.filter((e) => e.category === partId)
}

export function neighbours(entry: ContentEntry): { prev?: ContentEntry; next?: ContentEntry } {
  const list =
    entry.section === 'learn' ? learningPath : entry.section === 'build' ? buildSteps : referenceCategories.flatMap((c) => referenceIn(c.id))
  const i = list.findIndex((e) => e.slug === entry.slug)
  return { prev: list[i - 1], next: list[i + 1] }
}

export function hrefFor(entry: Pick<ContentEntry, 'section' | 'slug'>): string {
  return `/${entry.section}/${entry.slug}`
}

type MdxModule = { default: ComponentType<{ components?: Record<string, unknown> }> }
const modules = import.meta.glob<MdxModule>('/src/content/**/*.mdx')

/** Loads one article's compiled MDX on demand, so each page only downloads its own content. */
export function loadDocument(entry: ContentEntry): Promise<MdxModule> {
  const load = modules[`/src/content/${entry.file}`]
  if (!load) return Promise.reject(new Error(`No module for ${entry.file}`))
  return load()
}
