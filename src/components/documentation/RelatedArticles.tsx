import { BookOpen, FileCode2, Hammer } from 'lucide-react'
import { Link } from 'react-router'
import { getEntry, hrefFor } from '@/lib/content'
import { sectionInfo } from '@/lib/labels'
import type { ContentEntry } from '@/types/content'

/** Related lessons and reference pages, from the `related` frontmatter field. */
export function RelatedArticles({ entry }: { entry: ContentEntry }) {
  const items = entry.related.map(getEntry).filter((e): e is ContentEntry => !!e)
  if (!items.length) return null
  return (
    <section aria-labelledby="related-heading" className="mt-12">
      <h2 id="related-heading" className="mb-4 text-lg font-semibold">Related</h2>
      <ul className="grid gap-3 sm:grid-cols-2">
        {items.map((r) => {
          const Icon = r.section === 'learn' ? BookOpen : r.section === 'build' ? Hammer : FileCode2
          return (
            <li key={r.slug}>
              <Link to={hrefFor(r)} className="flex h-full gap-3 rounded-lg border border-line p-4 hover:border-accent">
                <Icon size={18} className="mt-0.5 shrink-0 text-accent" aria-hidden />
                <span>
                  <span className="block font-medium">{r.title}</span>
                  <span className="mt-0.5 block text-xs text-muted">{sectionInfo[r.section].kind}</span>
                </span>
              </Link>
            </li>
          )
        })}
      </ul>
    </section>
  )
}
