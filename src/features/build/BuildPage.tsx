import { ArrowRight, BookOpen, CheckCircle2, Clock, Code2, Flag, Info } from 'lucide-react'
import { Link } from 'react-router'
import { useProgress } from '@/app/providers/ProgressProvider'
import { buildPartBadge, buildPartGroup, buildParts, type BuildPart } from '@/config/curriculum'
import { site } from '@/config/site'
import { usePageTitle } from '@/hooks/usePageTitle'
import { buildSteps, hrefFor, stepsInPart } from '@/lib/content'

const howItWorks = [
  { icon: Code2, title: 'Real code, one piece at a time', text: 'Every step adds a few small files. Each code block says which file it belongs in.' },
  { icon: Info, title: 'Every block explained', text: 'Under each code block, an info panel says what the code is for and why it is written that way.' },
  { icon: BookOpen, title: 'Linked to the lessons', text: 'When a step uses an idea, it links to the lesson that explains it, so you can stop and read.' },
]

/** Overview of the "Build your own OS" guide, part by part. */
export default function BuildPage() {
  usePageTitle('Build your own OS')
  const { completed } = useProgress()
  const done = buildSteps.filter((e) => completed.includes(e.slug)).length
  const next = buildSteps.find((e) => !completed.includes(e.slug)) ?? buildSteps[0]

  return (
    <div className="max-w-4xl">
      <p className="text-sm font-medium text-accent">Hands-on guide</p>
      <h1 className="mt-1 text-3xl font-semibold tracking-tight sm:text-4xl">Build your own OS</h1>
      <p className="mt-3 max-w-2xl text-lg text-muted">
        Write a small operating system kernel for 64-bit x86 PCs, step by step, starting from an empty folder. You need to know some C. You do not
        need to know anything about operating systems yet: each step explains what you are doing and links to the lessons behind it.
      </p>

      <ul className="mt-8 grid gap-4 sm:grid-cols-3">
        {howItWorks.map(({ icon: Icon, title, text }) => (
          <li key={title} className="rounded-xl border border-line p-4">
            <Icon size={20} className="text-accent" aria-hidden />
            <p className="mt-2 font-medium">{title}</p>
            <p className="mt-1 text-sm text-muted">{text}</p>
          </li>
        ))}
      </ul>

      <div className="mt-8 flex flex-wrap items-center gap-4 rounded-xl border border-line bg-surface p-4">
        <div className="min-w-48 flex-1">
          <p className="text-sm text-muted">Your progress, saved in this browser</p>
          <div className="mt-2 h-2 overflow-hidden rounded-full bg-surface-2">
            <div className="h-full rounded-full bg-accent" style={{ width: `${buildSteps.length ? (done / buildSteps.length) * 100 : 0}%` }} />
          </div>
          <p className="mt-1.5 text-sm">{done} of {buildSteps.length} steps completed</p>
        </div>
        {next && (
          <Link to={hrefFor(next)} className="inline-flex min-h-11 items-center gap-2 rounded-lg bg-accent px-4 font-medium text-accent-fg">
            {done ? 'Continue' : 'Start'}: {next.title}
            <ArrowRight size={16} aria-hidden />
          </Link>
        )}
      </div>

      <p className="mt-4 text-sm text-muted">
        Stuck? The finished code for every step is in the{' '}
        <a href={`${site.repository}/tree/main/examples/build-your-own-os`} className="text-accent hover:underline">
          examples folder of the site's repository
        </a>
        , so you can compare it with yours.
      </p>

      <ol className="mt-10 space-y-6">
        {buildParts.filter((p) => buildPartGroup(p) === 'main').map((part) => (
          <PartCard key={part.id} part={part} completed={completed} />
        ))}
      </ol>

      <h2 className="mt-14 text-2xl font-semibold tracking-tight">Extra features</h2>
      <p className="mt-2 max-w-2xl text-muted">
        Optional add-ons for when the main parts are done. They build on the code from the last main step, and you can stop after any of them.
      </p>
      <ol className="mt-6 space-y-6">
        {buildParts.filter((p) => buildPartGroup(p) === 'extra').map((part) => (
          <PartCard key={part.id} part={part} completed={completed} />
        ))}
      </ol>

      <h2 className="mt-14 text-2xl font-semibold tracking-tight">Advanced</h2>
      <p className="mt-2 max-w-2xl text-muted">
        Harder topics that change how the kernel works inside. They build on the code from step 37, so do the extra features first.
      </p>
      <ol className="mt-6 space-y-6">
        {buildParts.filter((p) => buildPartGroup(p) === 'advanced').map((part) => (
          <PartCard key={part.id} part={part} completed={completed} />
        ))}
      </ol>
    </div>
  )
}

/** One part of the guide, with its steps and a tick for each one done. */
function PartCard({ part, completed }: { part: BuildPart; completed: string[] }) {
  const steps = stepsInPart(part.id)
  const Heading = buildPartGroup(part) === 'main' ? 'h2' : 'h3'   // extras and advanced parts sit under their own h2
  return (
    <li id={part.id} className="rounded-xl border border-line p-5">
      <div className="flex flex-wrap items-center gap-3">
        <span className="grid size-8 place-items-center rounded-full bg-accent-soft text-sm font-semibold text-accent">{buildPartBadge(part)}</span>
        <Heading className="text-xl font-semibold">{part.title}</Heading>
      </div>
      <p className="mt-2 text-muted">{part.summary}</p>
      {steps.length ? (
        <ul className="mt-4 divide-y divide-line rounded-lg border border-line">
          {steps.map((s) => (
            <li key={s.slug}>
              <Link to={hrefFor(s)} className="flex items-center gap-3 px-4 py-3 hover:bg-surface">
                {completed.includes(s.slug) ? (
                  <CheckCircle2 size={18} className="shrink-0 text-tip" aria-label="Completed" />
                ) : (
                  <span className="size-[18px] shrink-0 rounded-full border-2 border-line" aria-hidden />
                )}
                <span className="flex-1">
                  <span className="block font-medium">{s.title}</span>
                  <span className="block text-sm text-muted">{s.description}</span>
                </span>
                <span className="hidden shrink-0 items-center gap-1 text-xs text-muted sm:flex"><Clock size={12} aria-hidden />{s.estimatedTime} min</span>
              </Link>
            </li>
          ))}
        </ul>
      ) : (
        <p className="mt-4 rounded-lg border border-dashed border-line px-4 py-3 text-sm text-muted">The steps for this part are being written.</p>
      )}
      <p className="mt-4 flex items-start gap-2 text-sm">
        <Flag size={15} className="mt-0.5 shrink-0 text-accent" aria-hidden />
        <span><span className="font-medium">By the end:</span> <span className="text-muted">{part.result}</span></span>
      </p>
    </li>
  )
}
