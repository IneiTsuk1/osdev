import { ArrowRight, BookOpen, FileCode2, Hammer, Search } from 'lucide-react'
import { Link } from 'react-router'
import { useProgress } from '@/app/providers/ProgressProvider'
import { DifficultyBadge } from '@/components/ui/Badge'
import { stages } from '@/config/curriculum'
import { site } from '@/config/site'
import { usePageTitle } from '@/hooks/usePageTitle'
import { getEntry, hrefFor, learningPath, lessonsInStage } from '@/lib/content'

// What a reader's own kernel prints by the end of the path. Each line links to the stage that teaches it.
const bootLog = [
  { tag: 'boot', text: 'kernel loaded at 0xffffffff80000000', stage: 'boot-process' },
  { tag: 'mem', text: '126 MiB usable in 6 regions', stage: 'memory-management' },
  { tag: 'cpu', text: 'GDT and IDT loaded, 256 handlers', stage: 'kernel-fundamentals' },
  { tag: 'paging', text: 'kernel mapped to the higher half', stage: 'memory-management' },
  { tag: 'timer', text: 'ticking at 100 Hz', stage: 'hardware-interaction' },
  { tag: 'kbd', text: 'PS/2 keyboard ready', stage: 'hardware-interaction' },
  { tag: 'sched', text: 'started 2 user tasks', stage: 'os-features' },
]

function BootWindow() {
  return (
    <div className="overflow-hidden rounded-xl border border-line bg-[#0b0d12] text-[#d7dde8] shadow-2xl shadow-accent/10">
      <div className="flex items-center gap-2 border-b border-white/10 bg-white/[0.04] px-4 py-2.5">
        <span className="size-3 rounded-full bg-[#f87171]" />
        <span className="size-3 rounded-full bg-[#fbbf24]" />
        <span className="size-3 rounded-full bg-[#4ade80]" />
        <span className="ml-2 font-mono text-xs text-white/50">QEMU · your-os.iso</span>
      </div>
      <div className="p-4 font-mono text-[13px] leading-7 sm:p-5 sm:text-sm">
        {bootLog.map((l) => {
          const n = stages.findIndex((s) => s.id === l.stage) + 1
          return (
            <Link key={l.tag + l.text} to={`/learn#${l.stage}`} className="group flex gap-3 rounded px-1 hover:bg-white/5">
              <span className="w-16 shrink-0 text-[#60a5fa]">[{l.tag}]</span>
              <span className="min-w-0 flex-1 truncate">{l.text}</span>
              <span className="hidden shrink-0 text-xs text-white/35 group-hover:text-[#60a5fa] sm:inline">stage {n}</span>
            </Link>
          )
        })}
        <p className="mt-1 px-1 text-[#4ade80]">Hello from your own kernel!</p>
        <p className="px-1">
          &gt; <span className="inline-block h-4 w-2 translate-y-0.5 animate-pulse bg-[#d7dde8]" />
        </p>
      </div>
    </div>
  )
}

export default function HomePage() {
  usePageTitle()
  const { lastVisited, completed } = useProgress()
  const resume = getEntry(lastVisited)

  return (
    <>
      <section className="relative overflow-hidden border-b border-line">
        <div className="pointer-events-none absolute -top-40 right-0 h-[480px] w-[640px] rounded-full bg-accent/15 blur-3xl" aria-hidden />
        <div className="relative mx-auto grid max-w-[1240px] items-center gap-10 px-4 py-14 sm:px-6 lg:grid-cols-[minmax(0,1fr)_minmax(0,1.05fr)] lg:py-20">
          <div>
            <p className="text-sm font-medium text-accent">Operating system development, explained</p>
            <h1 className="mt-3 text-4xl leading-[1.05] font-semibold tracking-tight text-balance sm:text-5xl">
              Understand how computers work. Build your own operating system.
            </h1>
            <p className="mt-5 max-w-xl text-lg leading-relaxed text-muted">{site.description} Plain-language lessons first, exact technical reference when you need it.</p>
            <div className="mt-8 flex flex-wrap gap-3">
              <Link to={resume ? hrefFor(resume) : hrefFor(learningPath[0])} className="inline-flex min-h-12 items-center gap-2 rounded-lg bg-accent px-5 font-medium text-accent-fg hover:opacity-90">
                {resume ? `Continue: ${resume.title}` : 'Start learning'}
                <ArrowRight size={17} aria-hidden />
              </Link>
              <Link to="/reference" className="inline-flex min-h-12 items-center gap-2 rounded-lg border border-line bg-surface px-5 font-medium hover:border-muted/50">
                Browse the reference
              </Link>
            </div>
            {completed.length > 0 && <p className="mt-4 text-sm text-muted">{completed.length} of {learningPath.length} lessons completed in this browser.</p>}
          </div>
          <div>
            <BootWindow />
            <p className="mt-3 text-center text-sm text-muted">What your kernel will print by the end of the path. Select a line to see where you learn it.</p>
          </div>
        </div>
      </section>

      <section className="mx-auto max-w-[1240px] px-4 py-16 sm:px-6">
        <h2 className="text-2xl font-semibold tracking-tight sm:text-3xl">Three ways in, all linked together</h2>
        <div className="mt-8 grid gap-5 md:grid-cols-3">
          <Link to="/learn" className="group rounded-xl border border-line p-6 hover:border-accent">
            <BookOpen className="text-accent" aria-hidden />
            <h3 className="mt-4 text-xl font-semibold group-hover:text-accent">Learning path</h3>
            <p className="mt-2 text-muted">Guided lessons that explain why things work the way they do. Every new word is defined before it is used, every idea gets a diagram or a worked example, and each stage ends with something you can build.</p>
          </Link>
          <Link to="/build" className="group rounded-xl border border-line p-6 hover:border-accent">
            <Hammer className="text-accent" aria-hidden />
            <h3 className="mt-4 text-xl font-semibold group-hover:text-accent">Build your own OS</h3>
            <p className="mt-2 text-muted">A hands-on guide that takes you from an empty folder to a kernel that boots, prints and catches its own crashes. Every code block comes with an explanation of what it does and why, and links back to the lessons.</p>
          </Link>
          <Link to="/reference" className="group rounded-xl border border-line p-6 hover:border-accent">
            <FileCode2 className="text-accent" aria-hidden />
            <h3 className="mt-4 text-xl font-semibold group-hover:text-accent">Technical reference</h3>
            <p className="mt-2 text-muted">Exact structures, bit layouts and protocols, marked by architecture and checked against primary sources. Lessons link to it when you need the details; it links back when you need the concepts.</p>
          </Link>
        </div>
      </section>

      <section className="border-y border-line bg-surface">
        <div className="mx-auto max-w-[1240px] px-4 py-16 sm:px-6">
          <div className="flex flex-wrap items-end justify-between gap-4">
            <div>
              <h2 className="text-2xl font-semibold tracking-tight sm:text-3xl">From first principles to kernel engineering</h2>
              <p className="mt-2 max-w-2xl text-muted">Eight stages. Start at the beginning, or jump to the stage you need.</p>
            </div>
            <Link to="/learn" className="inline-flex items-center gap-1.5 font-medium text-accent hover:underline">See the full path <ArrowRight size={16} aria-hidden /></Link>
          </div>
          <ol className="mt-8 grid gap-4 sm:grid-cols-2 lg:grid-cols-4">
            {stages.map((s, i) => {
              const count = lessonsInStage(s.id).length
              return (
                <li key={s.id}>
                  <Link to={`/learn#${s.id}`} className="flex h-full flex-col rounded-xl border border-line bg-bg p-5 hover:border-accent">
                    <span className="flex items-center justify-between">
                      <span className="font-mono text-sm text-muted">{String(i + 1).padStart(2, '0')}</span>
                      <DifficultyBadge level={s.difficulty} />
                    </span>
                    <span className="mt-3 font-semibold">{s.title}</span>
                    <span className="mt-1 flex-1 text-sm text-muted">{s.summary}</span>
                    <span className="mt-3 text-xs text-muted">{count ? `${count} lesson${count > 1 ? 's' : ''}` : 'Coming soon'}</span>
                  </Link>
                </li>
              )
            })}
          </ol>
        </div>
      </section>

      <section className="mx-auto max-w-[1240px] px-4 py-16 sm:px-6">
        <div className="grid gap-10 lg:grid-cols-[minmax(0,1fr)_minmax(0,1fr)]">
          <div>
            <h2 className="text-2xl font-semibold tracking-tight sm:text-3xl">Every lesson follows the same shape</h2>
            <p className="mt-3 text-muted">So you always know where you are, whether the topic is binary numbers or page tables.</p>
            <button type="button" onClick={() => window.dispatchEvent(new KeyboardEvent('keydown', { key: 'k', ctrlKey: true }))} className="mt-6 inline-flex min-h-11 items-center gap-2 rounded-lg border border-line px-4 hover:border-accent">
              <Search size={16} aria-hidden /> Search everything
            </button>
          </div>
          <ol className="space-y-3">
            {[
              ['What is it?', 'The idea in plain English, before any jargon.'],
              ['How does it work?', 'A diagram or interactive model of the mechanism.'],
              ['Important terminology', 'The words you will meet next, each defined in a sentence.'],
              ['Practical example', 'A concrete walk-through or the smallest code that works.'],
              ['What have we learned?', 'A short recap, then a link to the next lesson.'],
            ].map(([t, d], i) => (
              <li key={t} className="flex gap-4 rounded-lg border border-line p-4">
                <span className="grid size-8 shrink-0 place-items-center rounded-full bg-accent-soft text-sm font-semibold text-accent">{i + 1}</span>
                <span><span className="block font-medium">{t}</span><span className="block text-sm text-muted">{d}</span></span>
              </li>
            ))}
          </ol>
        </div>
      </section>
    </>
  )
}
