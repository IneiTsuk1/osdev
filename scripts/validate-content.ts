// Checks every document's frontmatter and cross-links. Run: npm run validate
import { readContent } from '../plugins/content-index.ts'
import { buildIndex, ContentError } from '../src/lib/content-schema.ts'

try {
  const entries = buildIndex(readContent(process.cwd()))
  const count = (section: string) => entries.filter((e) => e.section === section).length
  console.log(
    `Content OK: ${entries.length} documents (${count('learn')} lessons, ${count('build')} build steps, ${count('reference')} reference).`,
  )
} catch (e) {
  console.error(e instanceof ContentError ? e.message : e)
  process.exit(1)
}
