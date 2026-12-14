/** Which half of the site a document belongs to. */
export type Section = 'learn' | 'reference' | 'build'

export type ContentType = 'tutorial' | 'reference' | 'guide'

export type Difficulty = 'beginner' | 'intermediate' | 'advanced' | 'expert'

/** "generic" means the idea applies to every architecture. */
export type Architecture = 'generic' | 'x86' | 'x86-64' | 'arm64' | 'riscv'

/**
 * original: written for this platform.
 * adapted: independently rewritten from a verified reference (listed in sources).
 */
export type ContentOrigin = 'original' | 'adapted'

export interface SourceLink {
  title: string
  url: string
}

/** The frontmatter every MDX document carries, after validation. */
export interface ContentFrontmatter {
  title: string
  description: string
  type: ContentType
  difficulty: Difficulty
  category: string
  estimatedTime: number
  order: number
  architecture: Architecture
  origin: ContentOrigin
  prerequisites: string[]
  related: string[]
  sources: SourceLink[]
}

export interface Heading {
  depth: 2 | 3
  text: string
  id: string
}

/** One entry of the generated content index (virtual:content-index). */
export interface ContentEntry extends ContentFrontmatter {
  slug: string
  section: Section
  /** Path relative to src/content, e.g. tutorials/foundations/cpu-fundamentals.mdx */
  file: string
  headings: Heading[]
  /** Plain text of the body, used for full-text search. */
  text: string
}
