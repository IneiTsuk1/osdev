/// <reference types="vite/client" />

declare module 'virtual:content-index' {
  import type { ContentEntry } from '@/types/content'
  const entries: ContentEntry[]
  export default entries
}

declare module '*.mdx' {
  import type { MDXProps } from 'mdx/types'
  import type { ComponentType } from 'react'
  export const frontmatter: Record<string, unknown>
  const Component: ComponentType<MDXProps>
  export default Component
}
