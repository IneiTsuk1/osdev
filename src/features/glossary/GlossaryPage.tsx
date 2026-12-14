import { Search } from 'lucide-react'
import { useEffect, useMemo, useState } from 'react'
import { Link, useLocation } from 'react-router'
import { getEntry, hrefFor } from '@/lib/content'
import { usePageTitle } from '@/hooks/usePageTitle'
import { cx } from '@/lib/labels'
import { glossary } from './glossaryData'

export default function GlossaryPage() {
  usePageTitle('Glossary')
  const [filter, setFilter] = useState('')
  const { hash } = useLocation()
  const target = hash.slice(1)

  const terms = useMemo(() => {
    const q = filter.trim().toLowerCase()
    return [...glossary]
      .sort((a, b) => a.term.localeCompare(b.term))
      .filter((t) => !q || [t.term, ...(t.aliases ?? []), t.definition].join(' ').toLowerCase().includes(q))
  }, [filter])

  useEffect(() => {
    if (target) document.getElementById(target)?.scrollIntoView({ block: 'center' })
  }, [target])

  const letters = [...new Set(terms.map((t) => t.term[0].toUpperCase()))]

  return (
    <div className="mx-auto max-w-4xl px-4 py-10 sm:px-6">
      <h1 className="text-3xl font-semibold tracking-tight sm:text-4xl">Glossary</h1>
      <p className="mt-3 max-w-2xl text-lg text-muted">
        Every term used on this site, explained in a sentence or two. Lessons link here the first time they use a word.
      </p>
      <label htmlFor="glossary-filter" className="sr-only">Filter terms</label>
      <div className="mt-6 flex max-w-md items-center gap-3 rounded-lg border border-line bg-surface px-4 focus-within:ring-2 focus-within:ring-accent">
        <Search size={17} className="text-muted" aria-hidden />
        <input
          id="glossary-filter"
          type="search"
          value={filter}
          onChange={(e) => setFilter(e.target.value)}
          placeholder="Filter terms"
          className="h-11 flex-1 bg-transparent outline-none"
        />
      </div>
      {letters.map((letter) => (
        <section key={letter} className="mt-10" aria-labelledby={`letter-${letter}`}>
          <h2 id={`letter-${letter}`} className="border-b border-line pb-2 text-sm font-semibold text-muted">{letter}</h2>
          <dl>
            {terms
              .filter((t) => t.term[0].toUpperCase() === letter)
              .map((t) => {
                const more = t.learnMore ? getEntry(t.learnMore) : undefined
                return (
                  <div
                    key={t.id}
                    id={t.id}
                    className={cx('scroll-mt-24 border-b border-line py-4', target === t.id && 'rounded-md bg-accent-soft px-3')}
                  >
                    <dt className="font-semibold">
                      {t.term}
                      {t.aliases?.length ? <span className="ml-2 text-sm font-normal text-muted">also {t.aliases.join(', ')}</span> : null}
                    </dt>
                    <dd className="mt-1 text-muted">
                      {t.definition}
                      {more && (
                        <>
                          {' '}
                          <Link to={hrefFor(more)} className="text-accent hover:underline">Learn more in {more.title}</Link>
                        </>
                      )}
                    </dd>
                  </div>
                )
              })}
          </dl>
        </section>
      ))}
      {!terms.length && <p className="mt-10 text-muted">No terms match “{filter}”.</p>}
    </div>
  )
}
