// Checks every document's frontmatter and cross-links. Run: npm run validate
import { readContent } from '../plugins/content-index.ts'
import { buildIndex, ContentError } from '../src/lib/content-schema.ts'

try {
  const entries = buildIndex(readContent(process.cwd()))
  const learn = entries.filter((e) => e.section === 'learn').length
  console.log(`Content OK: ${entries.length} documents (${learn} lessons, ${entries.length - learn} reference).`)
} catch (e) {
  console.error(e instanceof ContentError ? e.message : e)
  process.exit(1)
}
