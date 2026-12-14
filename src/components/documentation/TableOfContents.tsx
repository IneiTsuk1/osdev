import { useEffect, useState } from 'react'
import { cx } from '@/lib/labels'
import type { Heading } from '@/types/content'
import { ReadingProgress } from './ReadingProgress'

/** "On this page" list. Highlights the section currently in view. */
export function TableOfContents({ headings }: { headings: Heading[] }) {
  const [active, setActive] = useState<string>()

  useEffect(() => {
    const els = headings.map((h) => document.getElementById(h.id)).filter((e): e is HTMLElement => !!e)
    if (!els.length) return
    const observer = new IntersectionObserver(
      (records) => {
        const visible = records.filter((r) => r.isIntersecting).sort((a, b) => a.boundingClientRect.top - b.boundingClientRect.top)
        if (visible[0]) setActive(visible[0].target.id)
      },
      { rootMargin: '-80px 0px -65% 0px' },
    )
    els.forEach((e) => observer.observe(e))
    return () => observer.disconnect()
  }, [headings])

  function go(id: string) {
    document.getElementById(id)?.scrollIntoView({ behavior: 'smooth', block: 'start' })
    setActive(id)
  }

  if (!headings.length) return null
  return (
    <nav aria-label="On this page" className="text-sm">
      <p className="mb-3 font-semibold">On this page</p>
      <ul className="space-y-1 border-l border-line">
        {headings.map((h) => (
          <li key={h.id}>
            <button
              type="button"
              onClick={() => go(h.id)}
              className={cx(
                '-ml-px block w-full border-l py-1 text-left leading-snug',
                h.depth === 3 ? 'pl-6' : 'pl-3',
                active === h.id ? 'border-accent text-accent' : 'border-transparent text-muted hover:text-fg',
              )}
            >
              {h.text}
            </button>
          </li>
        ))}
      </ul>
      <ReadingProgress />
    </nav>
  )
}
