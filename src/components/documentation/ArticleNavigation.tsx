import { ArrowLeft, ArrowRight } from 'lucide-react'
import { Link } from 'react-router'
import { hrefFor, neighbours } from '@/lib/content'
import type { ContentEntry } from '@/types/content'

export function ArticleNavigation({ entry }: { entry: ContentEntry }) {
  const { prev, next } = neighbours(entry)
  return (
    <nav aria-label="Previous and next" className="mt-12 grid gap-4 sm:grid-cols-2">
      {prev ? (
        <Link to={hrefFor(prev)} className="group rounded-lg border border-line p-4 hover:border-accent">
          <span className="flex items-center gap-1.5 text-sm text-muted"><ArrowLeft size={14} aria-hidden />Previous</span>
          <span className="mt-1 block font-medium group-hover:text-accent">{prev.title}</span>
        </Link>
      ) : <span />}
      {next && (
        <Link to={hrefFor(next)} className="group rounded-lg border border-line p-4 text-right hover:border-accent">
          <span className="flex items-center justify-end gap-1.5 text-sm text-muted">Next<ArrowRight size={14} aria-hidden /></span>
          <span className="mt-1 block font-medium group-hover:text-accent">{next.title}</span>
        </Link>
      )}
    </nav>
  )
}
