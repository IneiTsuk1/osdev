// Validation and text extraction for MDX documents.
// Pure functions with relative imports only, so the Vite plugin, the
// validate-content script and unit tests can all share them.
import GithubSlugger from 'github-slugger'
import { buildParts, referenceCategories, stages } from '../config/curriculum.ts'
import type {
  Architecture,
  ContentEntry,
  ContentFrontmatter,
  ContentOrigin,
  ContentType,
  Difficulty,
  Heading,
  Section,
  SourceLink,
} from '../types/content.ts'

const difficulties: Difficulty[] = ['beginner', 'intermediate', 'advanced', 'expert']
const types: ContentType[] = ['tutorial', 'reference', 'guide']
const architectures: Architecture[] = ['generic', 'x86', 'x86-64', 'arm64', 'riscv']
const origins: ContentOrigin[] = ['original', 'adapted']
/** Must match CalloutType in src/components/ui/Callout.tsx. */
const calloutTypes = ['note', 'tip', 'warning', 'danger', 'remember']

export class ContentError extends Error {}

type Raw = Record<string, unknown>

function str(data: Raw, key: string, file: string): string {
  const v = data[key]
  if (typeof v !== 'string' || v.trim() === '') throw new ContentError(`${file}: "${key}" must be a non-empty string`)
  return v.trim()
}

function oneOf<T extends string>(data: Raw, key: string, allowed: T[], file: string, fallback?: T): T {
  const v = data[key] ?? fallback
  if (typeof v !== 'string' || !allowed.includes(v as T))
    throw new ContentError(`${file}: "${key}" must be one of ${allowed.join(', ')} (got ${JSON.stringify(v)})`)
  return v as T
}

function strList(data: Raw, key: string, file: string): string[] {
  const v = data[key] ?? []
  if (!Array.isArray(v) || v.some((x) => typeof x !== 'string'))
    throw new ContentError(`${file}: "${key}" must be a list of slugs`)
  return v as string[]
}

function sources(data: Raw, file: string): SourceLink[] {
  const v = data.sources ?? []
  if (!Array.isArray(v)) throw new ContentError(`${file}: "sources" must be a list`)
  return v.map((s, i) => {
    if (typeof s !== 'object' || s === null) throw new ContentError(`${file}: sources[${i}] must have title and url`)
    const { title, url } = s as Raw
    if (typeof title !== 'string' || typeof url !== 'string' || !/^https:\/\//.test(url))
      throw new ContentError(`${file}: sources[${i}] needs a title and an https url`)
    return { title, url }
  })
}

/** Section comes from the folder: tutorials → learn, reference → reference, build → build. */
export function sectionOf(file: string): Section {
  if (file.startsWith('tutorials/')) return 'learn'
  if (file.startsWith('reference/')) return 'reference'
  if (file.startsWith('build/')) return 'build'
  throw new ContentError(`${file}: documents must live under tutorials/, reference/ or build/`)
}

/** The document type each section holds. */
const typeForSection: Record<Section, ContentType> = { learn: 'tutorial', reference: 'reference', build: 'guide' }

function categoriesFor(section: Section): string[] {
  if (section === 'learn') return stages.map((s) => s.id)
  if (section === 'reference') return referenceCategories.map((c) => c.id)
  return buildParts.map((p) => p.id)
}

export function slugOf(file: string): string {
  const name = file.split('/').pop() ?? ''
  return name.replace(/\.mdx$/, '')
}

export function parseFrontmatter(data: Raw, file: string): ContentFrontmatter {
  const section = sectionOf(file)
  const type = oneOf(data, 'type', types, file)
  if (typeForSection[section] !== type)
    throw new ContentError(`${file}: documents in this folder must have type "${typeForSection[section]}"`)
  const category = str(data, 'category', file)
  const known = categoriesFor(section)
  if (!known.includes(category))
    throw new ContentError(`${file}: unknown category "${category}". Known: ${known.join(', ')}`)
  const estimatedTime = data.estimatedTime
  if (typeof estimatedTime !== 'number' || estimatedTime <= 0)
    throw new ContentError(`${file}: "estimatedTime" must be a positive number of minutes`)
  const order = data.order ?? 100
  if (typeof order !== 'number') throw new ContentError(`${file}: "order" must be a number`)
  return {
    title: str(data, 'title', file),
    description: str(data, 'description', file),
    type,
    difficulty: oneOf(data, 'difficulty', difficulties, file),
    category,
    estimatedTime,
    order,
    architecture: oneOf(data, 'architecture', architectures, file, 'generic'),
    origin: oneOf(data, 'origin', origins, file, 'original'),
    prerequisites: strList(data, 'prerequisites', file),
    related: strList(data, 'related', file),
    sources: sources(data, file),
  }
}

/** Remove fenced code blocks, keeping a marker so line structure survives. */
function withoutCode(body: string): string {
  return body.replace(/^(```|~~~)[\s\S]*?^\1\s*$/gm, '')
}

/** h2 and h3 headings with the same ids rehype-slug will give them. */
export function extractHeadings(body: string): Heading[] {
  const slugger = new GithubSlugger()
  const out: Heading[] = []
  for (const line of withoutCode(body).split('\n')) {
    const m = /^(#{1,6})\s+(.+?)\s*#*\s*$/.exec(line)
    if (!m) continue
    const text = m[2].replace(/`([^`]*)`/g, '$1').replace(/\*\*?([^*]+)\*\*?/g, '$1').replace(/\[([^\]]+)\]\([^)]*\)/g, '$1')
    const id = slugger.slug(text)
    if (m[1].length === 2 || m[1].length === 3) out.push({ depth: m[1].length as 2 | 3, text, id })
  }
  return out
}

/** A rough plain-text version of an MDX body for search. */
export function extractText(body: string): string {
  return withoutCode(body)
    .replace(/^(import|export)\s.*$/gm, '')
    .replace(/\{\/\*[\s\S]*?\*\/\}/g, '')
    .replace(/<[^>]+>/g, ' ')
    .replace(/!?\[([^\]]*)\]\([^)]*\)/g, '$1')
    .replace(/[#*_`>|]/g, ' ')
    .replace(/\s+/g, ' ')
    .trim()
}

/** Document links inside a body: markdown links to /learn, /reference or /build pages, and <LearnMore slugs>. */
export function bodyLinks(body: string): { slug: string; where: string }[] {
  const out: { slug: string; where: string }[] = []
  const text = withoutCode(body)
  for (const m of text.matchAll(/\]\(\/(?:learn|reference|build)\/([a-z0-9-]+)/g)) out.push({ slug: m[1], where: 'a link' })
  for (const m of text.matchAll(/<LearnMore[^>]*slugs=\{\[([^\]]*)\]/g))
    for (const id of m[1].matchAll(/['"]([a-z0-9-]+)['"]/g)) out.push({ slug: id[1], where: '<LearnMore>' })
  return out
}

export interface RawDocument {
  file: string
  data: Raw
  body: string
}

/** Build and cross-check the whole index. Throws ContentError listing every problem. */
export function buildIndex(docs: RawDocument[]): ContentEntry[] {
  const problems: string[] = []
  const entries: ContentEntry[] = []
  for (const d of docs) {
    try {
      entries.push({
        ...parseFrontmatter(d.data, d.file),
        slug: slugOf(d.file),
        section: sectionOf(d.file),
        file: d.file,
        headings: extractHeadings(d.body),
        text: extractText(d.body),
      })
    } catch (e) {
      problems.push(e instanceof Error ? e.message : String(e))
    }
  }
  const seen = new Map<string, string>()
  for (const e of entries) {
    const other = seen.get(e.slug)
    if (other) problems.push(`${e.file}: slug "${e.slug}" is already used by ${other}`)
    seen.set(e.slug, e.file)
  }
  for (const e of entries) {
    for (const ref of [...e.prerequisites, ...e.related])
      if (!seen.has(ref)) problems.push(`${e.file}: links to unknown document "${ref}"`)
  }
  for (const d of docs) {
    for (const m of withoutCode(d.body).matchAll(/<Callout[^>]*\btype="([^"]*)"/g))
      if (!calloutTypes.includes(m[1])) problems.push(`${d.file}: <Callout type="${m[1]}"> is not one of ${calloutTypes.join(', ')}`)
    for (const ref of bodyLinks(d.body))
      if (!seen.has(ref.slug)) problems.push(`${d.file}: ${ref.where} points to unknown document "${ref.slug}"`)
  }
  if (problems.length) throw new ContentError(`Content validation failed:\n  - ${problems.join('\n  - ')}`)
  return entries.sort((a, b) => a.section.localeCompare(b.section) || a.order - b.order || a.title.localeCompare(b.title))
}
