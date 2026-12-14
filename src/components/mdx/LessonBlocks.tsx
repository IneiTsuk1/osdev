import { Beaker, Target } from 'lucide-react'
import { Children, type ReactNode } from 'react'
import { getTerm } from '@/features/glossary/glossaryData'

/** "By the end of this lesson you will…" list at the top of a lesson. */
export function LearningObjectives({ title, children }: { title?: string; children: ReactNode }) {
  return (
    <section className="not-article my-8 rounded-lg border border-line bg-surface p-5">
      <p className="mb-2 flex items-center gap-2 font-semibold">
        <Target size={17} className="text-accent" aria-hidden />
        {title ?? 'By the end of this lesson you will be able to'}
      </p>
      <div className="text-[0.97rem] text-muted [&_li]:mt-1 [&_ul]:list-disc [&_ul]:pl-5">{children}</div>
    </section>
  )
}

/** A worked, concrete walk-through of the idea just explained. */
export function PracticalExample({ title, children }: { title?: string; children: ReactNode }) {
  return (
    <section className="not-article my-8 overflow-hidden rounded-lg border border-line">
      <p className="flex items-center gap-2 border-b border-line bg-surface px-5 py-3 font-semibold">
        <Beaker size={17} className="text-accent" aria-hidden />
        {title ?? 'Practical example'}
      </p>
      <div className="article space-y-3 p-5 !text-[0.98rem]">{children}</div>
    </section>
  )
}

/** Numbered steps for a process. Each direct child becomes one step. */
export function Steps({ children }: { children: ReactNode }) {
  const items = Children.toArray(children)
  return (
    <ol className="not-article my-6 space-y-0">
      {items.map((child, i) => (
        <li key={i} className="relative grid grid-cols-[2rem_minmax(0,1fr)] gap-4 pb-5 last:pb-0">
          {i < items.length - 1 && <span className="absolute top-8 bottom-0 left-[0.95rem] w-px bg-line" aria-hidden />}
          <span className="grid size-8 place-items-center rounded-full border border-accent/40 bg-accent-soft text-sm font-semibold text-accent">{i + 1}</span>
          <div className="pt-1 [&_p]:m-0 [&_strong]:font-semibold">{child}</div>
        </li>
      ))}
    </ol>
  )
}

/** A definition list of glossary terms: <Terminology ids={['register', 'alu']} /> */
export function Terminology({ ids }: { ids: string[] }) {
  const terms = ids.map(getTerm).filter((t) => !!t)
  return (
    <dl className="not-article my-6 grid gap-3 sm:grid-cols-2">
      {terms.map((t) => (
        <div key={t.id} className="rounded-lg border border-line p-4">
          <dt className="font-semibold">{t.term}</dt>
          <dd className="mt-1 text-[0.95rem] leading-relaxed text-muted">{t.definition}</dd>
        </div>
      ))}
    </dl>
  )
}

/** Short recap at the end of a lesson. */
export function Summary({ children }: { children: ReactNode }) {
  return (
    <section className="not-article my-8 rounded-lg border border-accent/30 bg-accent-soft p-5 [&_li]:mt-1.5 [&_ul]:list-disc [&_ul]:pl-5">
      {children}
    </section>
  )
}
