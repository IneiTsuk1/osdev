import { BookOpen, FileCode2, Hammer, Hash, Quote } from 'lucide-react'
import { Link } from 'react-router'
import { hrefFor } from '@/lib/content'
import { cx, sectionInfo } from '@/lib/labels'
import type { SearchResult } from './searchEngine'

export function resultHref(r: SearchResult): string {
  if (r.kind === 'term') return `/glossary#${r.id}`
  return hrefFor(r.entry) + (r.heading ? `#${r.heading.id}` : '')
}

export function SearchResults({
  results,
  active = -1,
  onPick,
}: {
  results: SearchResult[]
  active?: number
  onPick?: () => void
}) {
  return (
    <ul role="listbox" aria-label="Search results" className="space-y-1">
      {results.map((r, i) => {
        const Icon = r.kind === 'term' ? Quote : r.entry.section === 'learn' ? BookOpen : r.entry.section === 'build' ? Hammer : FileCode2
        return (
          <li key={r.kind === 'term' ? `t-${r.id}` : `d-${r.entry.slug}`} role="option" aria-selected={i === active}>
            <Link
              to={resultHref(r)}
              onClick={onPick}
              className={cx(
                'flex gap-3 rounded-md px-3 py-2.5 hover:bg-surface-2',
                i === active && 'bg-accent-soft ring-1 ring-accent/40',
              )}
            >
              <Icon size={18} className="mt-0.5 shrink-0 text-muted" aria-hidden />
              <span className="min-w-0">
                <span className="block font-medium">
                  {r.kind === 'term' ? r.term : r.entry.title}
                  {r.kind === 'document' && r.heading && (
                    <span className="ml-1.5 inline-flex items-center gap-0.5 text-sm font-normal text-muted">
                      <Hash size={12} aria-hidden />
                      {r.heading.text}
                    </span>
                  )}
                </span>
                <span className="line-clamp-2 block text-sm text-muted">
                  {r.kind === 'term' ? r.definition : r.entry.description}
                </span>
                <span className="mt-0.5 block text-xs text-muted/80">
                  {r.kind === 'term' ? 'Glossary' : sectionInfo[r.entry.section].kind}
                </span>
              </span>
            </Link>
          </li>
        )
      })}
    </ul>
  )
}
