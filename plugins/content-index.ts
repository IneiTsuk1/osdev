// Vite plugin: reads every MDX file under src/content, validates its
// frontmatter and exposes the result as `virtual:content-index`.
// The app uses it for navigation, search and learning progression without
// loading every article up front.
import { readdirSync, readFileSync } from 'node:fs'
import { join, relative } from 'node:path'
import matter from 'gray-matter'
import type { Plugin } from 'vite'
import { buildIndex, type RawDocument } from '../src/lib/content-schema.ts'

const VIRTUAL_ID = 'virtual:content-index'
const RESOLVED_ID = '\0' + VIRTUAL_ID

function walk(dir: string): string[] {
  return readdirSync(dir, { withFileTypes: true }).flatMap((e) => {
    const p = join(dir, e.name)
    if (e.isDirectory()) return walk(p)
    return e.name.endsWith('.mdx') ? [p] : []
  })
}

export function readContent(root: string): RawDocument[] {
  const dir = join(root, 'src/content')
  return walk(dir).map((path) => {
    const { data, content } = matter(readFileSync(path, 'utf8'))
    return { file: relative(dir, path).split('\\').join('/'), data, body: content }
  })
}

export function contentIndex(): Plugin {
  let root = process.cwd()
  return {
    name: 'osdev-content-index',
    configResolved(config) {
      root = config.root
    },
    resolveId(id) {
      return id === VIRTUAL_ID ? RESOLVED_ID : undefined
    },
    load(id) {
      if (id !== RESOLVED_ID) return
      const contentDir = join(root, 'src/content')
      for (const f of walk(contentDir)) this.addWatchFile(f)
      const entries = buildIndex(readContent(root))
      return `export default ${JSON.stringify(entries)}`
    },
    handleHotUpdate({ file, server }) {
      if (!file.endsWith('.mdx')) return
      const mod = server.moduleGraph.getModuleById(RESOLVED_ID)
      if (mod) server.moduleGraph.invalidateModule(mod)
    },
  }
}
