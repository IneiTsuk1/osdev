import { BookOpen, ExternalLink, Globe } from 'lucide-react'
import { useEffect } from 'react'
import { Link, useLocation } from 'react-router'
import { books, furtherReading, onlineResources, type Book } from '@/config/resources'
import { usePageTitle } from '@/hooks/usePageTitle'
import { getEntry, hrefFor } from '@/lib/content'
import type { ContentEntry } from '@/types/content'

/** Pages that point to a book, so readers can see where it is used. */
function pagesUsing(book: Book['id']): ContentEntry[] {
  return Object.entries(furtherReading)
    .filter(([, rs]) => rs.some((r) => r.book === book))
    .map(([slug]) => getEntry(slug))
    .filter((e): e is ContentEntry => !!e)
}

function citation(b: Book): string {
  return `${b.authors}. ${b.title}, ${b.edition}. ${b.publisher}, ${b.year}.${b.isbn ? ` ISBN ${b.isbn}.` : ''}`
}

export default function ResourcesPage() {
  usePageTitle('Resources')
  const { hash } = useLocation()
  useEffect(() => {
    if (hash) document.getElementById(decodeURIComponent(hash.slice(1)))?.scrollIntoView()
  }, [hash])
  return (
    <div className="mx-auto max-w-4xl px-4 py-12 sm:px-6">
      <h1 className="text-3xl font-semibold tracking-tight sm:text-4xl">Resources</h1>
      <p className="mt-3 max-w-2xl text-lg text-muted">
        Books and references for going further. Lessons and build steps link to the matching chapters in a "Further reading" box at the end of
        each page.
      </p>

      <h2 className="mt-12 flex items-center gap-2 text-2xl font-semibold"><BookOpen size={22} className="text-accent" aria-hidden />Textbooks</h2>
      <p className="mt-2 text-muted">
        Our lessons focus on building a kernel. These books explain the theory behind it in more depth: why operating systems are designed the way
        they are, and how the big systems do it. If you only read one, start with OSTEP: it is free.
      </p>

      <div className="mt-6 space-y-6">
        {books.map((b) => {
          const pages = pagesUsing(b.id)
          return (
            <article key={b.id} id={b.id} className="scroll-mt-24 rounded-xl border border-line p-5 sm:p-6">
              <div className="flex flex-wrap items-start justify-between gap-3">
                <div>
                  <h3 className="text-xl font-semibold">{b.title}</h3>
                  <p className="mt-1 text-muted">{b.authors}</p>
                </div>
                {b.free && <span className="rounded-full border border-tip/40 bg-tip/10 px-2.5 py-0.5 text-xs font-medium text-tip">Free online</span>}
              </div>
              <p className="mt-4">{b.description}</p>
              <p className="mt-3"><span className="font-medium">Best for:</span> <span className="text-muted">{b.bestFor}</span></p>
              <p className="mt-3 text-sm text-muted">{b.editionNote}</p>
              <p className="mt-4 rounded-lg bg-surface px-3 py-2 font-mono text-[0.8rem] leading-relaxed text-muted">{citation(b)}</p>
              <a href={b.url} rel="noreferrer" className="mt-4 inline-flex min-h-10 items-center gap-1.5 font-medium text-accent hover:underline">
                {b.free ? 'Read it free at ' : 'Official book page: '}{new URL(b.url).hostname.replace(/^www\./, '')}
                <ExternalLink size={14} aria-hidden />
              </a>
              {pages.length > 0 && (
                <details className="mt-4 text-sm">
                  <summary className="cursor-pointer text-muted hover:text-fg">Used by {pages.length} pages on this site</summary>
                  <ul className="mt-2 flex flex-wrap gap-2">
                    {pages.map((p) => (
                      <li key={p.slug}><Link to={hrefFor(p)} className="inline-block rounded-md border border-line px-2 py-1 hover:border-accent">{p.title}</Link></li>
                    ))}
                  </ul>
                </details>
              )}
            </article>
          )
        })}
      </div>

      <h2 className="mt-14 flex items-center gap-2 text-2xl font-semibold"><Globe size={22} className="text-accent" aria-hidden />Free online references</h2>
      <ul className="mt-6 grid gap-4 sm:grid-cols-2">
        {onlineResources.map((r) => (
          <li key={r.url}>
            <a href={r.url} rel="noreferrer" className="block h-full rounded-xl border border-line p-4 hover:border-accent">
              <span className="flex items-center gap-1.5 font-medium">{r.title}<ExternalLink size={13} className="text-muted" aria-hidden /></span>
              <span className="mt-1 block text-sm text-muted">{r.description}</span>
            </a>
          </li>
        ))}
      </ul>

      <p className="mt-12 text-sm text-muted">
        The descriptions and chapter lists on this site are our own. We do not reproduce text or figures from these books; please buy or borrow
        the commercial ones from their publishers or a library.
      </p>
    </div>
  )
}
