import type { ReactNode } from 'react'
import { Link } from 'react-router'
import { getTerm } from '@/features/glossary/glossaryData'

/**
 * Marks the first use of a technical word. Shows its plain definition on hover
 * or keyboard focus and links to the glossary:  <Term id="register">registers</Term>
 */
export function Term({ id, children }: { id: string; children?: ReactNode }) {
  const t = getTerm(id)
  if (!t) {
    if (import.meta.env.DEV) console.warn(`<Term id="${id}"> is not in the glossary`)
    return <>{children}</>
  }
  return (
    <span className="group relative inline">
      <Link
        to={`/glossary#${t.id}`}
        className="!text-fg !no-underline decoration-accent decoration-dotted underline-offset-4 [text-decoration-line:underline!important] hover:!text-accent"
        aria-describedby={`term-${t.id}`}
      >
        {children ?? t.term}
      </Link>
      <span
        id={`term-${t.id}`}
        role="tooltip"
        className="pointer-events-none invisible absolute bottom-full left-0 z-20 mb-2 w-72 rounded-lg border border-line bg-bg p-3 text-sm leading-snug font-normal text-fg opacity-0 shadow-xl transition-opacity group-focus-within:visible group-focus-within:opacity-100 group-hover:visible group-hover:opacity-100"
      >
        <span className="block font-semibold">{t.term}</span>
        <span className="mt-1 block text-muted">{t.definition}</span>
      </span>
    </span>
  )
}
