import { ArrowRight, CheckCircle2, Clock, Flag } from 'lucide-react'
import { Link } from 'react-router'
import { useProgress } from '@/app/providers/ProgressProvider'
import { DifficultyBadge } from '@/components/ui/Badge'
import { stages } from '@/config/curriculum'
import { usePageTitle } from '@/hooks/usePageTitle'
import { getEntry, hrefFor, learningPath, lessonsInStage } from '@/lib/content'

/** Overview of the whole learning path, stage by stage. */
export default function LearnPage() {
  usePageTitle('Learning path')
  const { completed, lastVisited } = useProgress()
  const done = learningPath.filter((e) => completed.includes(e.slug)).length
  const resume = getEntry(lastVisited) ?? learningPath.find((e) => !completed.includes(e.slug)) ?? learningPath[0]

  return (
    <div className="max-w-4xl">
      <h1 className="text-3xl font-semibold tracking-tight sm:text-4xl">The learning path</h1>
      <p className="mt-3 max-w-2xl text-lg text-muted">
        Eight stages, from what a computer is to multicore kernels. Each stage ends with a milestone you can build. Go in order the first time:
        every lesson lists what it builds on.
      </p>
      <div className="mt-6 flex flex-wrap items-center gap-4 rounded-xl border border-line bg-surface p-4">
        <div className="min-w-48 flex-1">
          <p className="text-sm text-muted">Your progress, saved in this browser</p>
          <div className="mt-2 h-2 overflow-hidden rounded-full bg-surface-2">
            <div className="h-full rounded-full bg-accent" style={{ width: `${learningPath.length ? (done / learningPath.length) * 100 : 0}%` }} />
          </div>
          <p className="mt-1.5 text-sm">{done} of {learningPath.length} lessons completed</p>
        </div>
        {resume && (
          <Link to={hrefFor(resume)} className="inline-flex min-h-11 items-center gap-2 rounded-lg bg-accent px-4 font-medium text-accent-fg">
            {done || lastVisited ? 'Continue' : 'Start'}: {resume.title}
            <ArrowRight size={16} aria-hidden />
          </Link>
        )}
      </div>

      <ol className="mt-10 space-y-6">
        {stages.map((s, i) => {
          const lessons = lessonsInStage(s.id)
          return (
            <li key={s.id} className="rounded-xl border border-line p-5" id={s.id}>
              <div className="flex flex-wrap items-center gap-3">
                <span className="grid size-8 place-items-center rounded-full bg-accent-soft text-sm font-semibold text-accent">{i + 1}</span>
                <h2 className="text-xl font-semibold">{s.title}</h2>
                <DifficultyBadge level={s.difficulty} />
              </div>
              <p className="mt-2 text-muted">{s.summary}</p>
              {lessons.length ? (
                <ul className="mt-4 divide-y divide-line rounded-lg border border-line">
                  {lessons.map((l) => (
                    <li key={l.slug}>
                      <Link to={hrefFor(l)} className="flex items-center gap-3 px-4 py-3 hover:bg-surface">
                        {completed.includes(l.slug) ? <CheckCircle2 size={18} className="shrink-0 text-tip" aria-label="Completed" /> : <span className="size-[18px] shrink-0 rounded-full border-2 border-line" aria-hidden />}
                        <span className="flex-1">
                          <span className="block font-medium">{l.title}</span>
                          <span className="block text-sm text-muted">{l.description}</span>
                        </span>
                        <span className="hidden shrink-0 items-center gap-1 text-xs text-muted sm:flex"><Clock size={12} aria-hidden />{l.estimatedTime} min</span>
                      </Link>
                    </li>
                  ))}
                </ul>
              ) : (
                <p className="mt-4 rounded-lg border border-dashed border-line px-4 py-3 text-sm text-muted">Lessons for this stage are being written.</p>
              )}
              <p className="mt-4 flex items-start gap-2 text-sm"><Flag size={15} className="mt-0.5 shrink-0 text-accent" aria-hidden /><span><span className="font-medium">Milestone:</span> <span className="text-muted">{s.milestone}</span></span></p>
            </li>
          )
        })}
      </ol>
    </div>
  )
}
