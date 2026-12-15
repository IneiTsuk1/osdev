import { CheckCircle2, ChevronRight, Circle } from 'lucide-react'
import { useState } from 'react'
import { NavLink, useLocation } from 'react-router'
import { useProgress } from '@/app/providers/ProgressProvider'
import { buildPartLabel, buildParts, referenceCategories, stages } from '@/config/curriculum'
import { hrefFor, lessonsInStage, referenceIn, stepsInPart } from '@/lib/content'
import { cx, difficultyLabel, sectionInfo } from '@/lib/labels'
import type { ContentEntry } from '@/types/content'

interface Group {
  id: string
  title: string
  hint?: string
  empty?: string
  items: ContentEntry[]
}

function SidebarGroup({ group, onNavigate, showProgress }: { group: Group; onNavigate?: () => void; showProgress: boolean }) {
  const { pathname } = useLocation()
  const { isComplete } = useProgress()
  const containsActive = group.items.some((e) => pathname === hrefFor(e))
  const [open, setOpen] = useState(group.items.length > 0)
  const expanded = open || containsActive

  return (
    <li>
      <button
        type="button"
        onClick={() => setOpen(!expanded)}
        className="flex w-full items-center gap-2 rounded-md px-2 py-2 text-left text-[13px] font-semibold text-fg hover:bg-surface"
        aria-expanded={expanded}
      >
        <ChevronRight size={14} className={cx('shrink-0 text-muted transition-transform', expanded && 'rotate-90')} aria-hidden />
        <span className="flex-1">{group.title}</span>
        {group.hint && <span className="text-[11px] font-normal text-muted">{group.hint}</span>}
      </button>
      {expanded && (
        <ul className="mb-2 ml-[15px] border-l border-line">
          {group.items.length === 0 && <li className="py-1.5 pl-4 text-[13px] text-muted/80">{group.empty ?? 'Lessons coming soon'}</li>}
          {group.items.map((e) => {
            const done = showProgress && isComplete(e.slug)
            return (
              <li key={e.slug}>
                <NavLink
                  to={hrefFor(e)}
                  onClick={onNavigate}
                  className={({ isActive }) =>
                    cx(
                      '-ml-px flex items-center gap-2 border-l py-1.5 pr-2 pl-4 text-[14px] leading-snug',
                      isActive ? 'border-accent font-medium text-accent' : 'border-transparent text-muted hover:border-muted hover:text-fg',
                    )
                  }
                >
                  <span className="flex-1">{e.title}</span>
                  {showProgress &&
                    (done ? (
                      <CheckCircle2 size={14} className="shrink-0 text-tip" aria-label="Completed" />
                    ) : (
                      <Circle size={14} className="shrink-0 text-line" aria-hidden />
                    ))}
                </NavLink>
              </li>
            )
          })}
        </ul>
      )}
    </li>
  )
}

/** Left navigation. Shows the learning path, the build guide or the reference library, depending on the section. */
export function Sidebar({ onNavigate }: { onNavigate?: () => void }) {
  const { pathname } = useLocation()
  const section = pathname.startsWith('/reference') ? 'reference' : pathname.startsWith('/build') ? 'build' : 'learn'

  const groups: Group[] =
    section === 'learn'
      ? stages.map((s, i) => ({ id: s.id, title: `${i + 1}. ${s.title}`, hint: difficultyLabel[s.difficulty], items: lessonsInStage(s.id) }))
      : section === 'build'
        ? buildParts.map((p) => ({ id: p.id, title: `${buildPartLabel(p)}: ${p.title}`, empty: 'Steps coming soon', items: stepsInPart(p.id) }))
        : referenceCategories.map((c) => ({ id: c.id, title: c.title, items: referenceIn(c.id) }))

  const label = section === 'learn' ? 'Learning path' : section === 'build' ? 'Build your own OS' : 'Reference library'

  return (
    <nav aria-label={label} className="text-sm">
      <div className="mb-4 grid grid-cols-3 gap-1 rounded-lg border border-line bg-surface p-1">
        {(['learn', 'build', 'reference'] as const).map((s) => (
          <NavLink
            key={s}
            to={sectionInfo[s].home}
            onClick={onNavigate}
            className={cx(
              'rounded-md py-1.5 text-center text-[13px] font-medium',
              section === s ? 'bg-bg text-fg shadow-sm ring-1 ring-line' : 'text-muted hover:text-fg',
            )}
          >
            {s === 'build' ? 'Build' : sectionInfo[s].name}
          </NavLink>
        ))}
      </div>
      <ul className="space-y-0.5">
        {groups.map((g) => (
          <SidebarGroup key={g.id} group={g} onNavigate={onNavigate} showProgress={section !== 'reference'} />
        ))}
      </ul>
    </nav>
  )
}
