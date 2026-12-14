import { ExternalLink } from 'lucide-react'
import type { ContentEntry } from '@/types/content'

/** External sources this page was checked against, from the `sources` frontmatter field. */
export function SourceReferences({ entry }: { entry: ContentEntry }) {
  if (!entry.sources.length) return null
  return (
    <section aria-labelledby="sources-heading" className="mt-10 rounded-lg border border-line bg-surface p-5">
      <h2 id="sources-heading" className="text-sm font-semibold">Sources and further reading</h2>
      <ul className="mt-3 space-y-2 text-sm">
        {entry.sources.map((s) => (
          <li key={s.url}>
            <a href={s.url} className="inline-flex items-center gap-1.5 text-accent hover:underline" rel="noreferrer">
              {s.title}
              <ExternalLink size={12} aria-hidden />
            </a>
          </li>
        ))}
      </ul>
    </section>
  )
}
