import { Clock, Cpu, PenLine } from 'lucide-react'
import { Link } from 'react-router'
import { buildParts, referenceCategories, stages } from '@/config/curriculum'
import { Badge, DifficultyBadge } from '@/components/ui/Badge'
import { getEntry, hrefFor } from '@/lib/content'
import { architectureLabel, sectionInfo } from '@/lib/labels'
import type { ContentEntry } from '@/types/content'

export function ArticleHeader({ entry }: { entry: ContentEntry }) {
  const info = sectionInfo[entry.section]
  const groups = entry.section === 'learn' ? stages : entry.section === 'build' ? buildParts : referenceCategories
  const group = groups.find((g) => g.id === entry.category)
  const readLabel = entry.section === 'learn' ? 'lesson' : entry.section === 'build' ? 'step' : 'read'
  const prereqs = entry.prerequisites.map(getEntry).filter((e): e is ContentEntry => !!e)

  return (
    <header className="mb-10 border-b border-line pb-8">
      <nav aria-label="Breadcrumb" className="mb-4 text-sm text-muted">
        <ol className="flex flex-wrap items-center gap-1.5">
          <li><Link to={info.home} className="hover:text-fg">{info.name}</Link></li>
          <li aria-hidden>/</li>
          <li>{group?.title}</li>
        </ol>
      </nav>
      <h1 className="text-3xl leading-tight font-semibold tracking-tight text-balance sm:text-[2.6rem]">{entry.title}</h1>
      <p className="mt-4 max-w-[62ch] text-lg leading-relaxed text-muted">{entry.description}</p>
      <div className="mt-5 flex flex-wrap gap-2">
        <DifficultyBadge level={entry.difficulty} />
        <Badge><Clock size={12} aria-hidden />{entry.estimatedTime} min {readLabel}</Badge>
        <Badge><Cpu size={12} aria-hidden />{architectureLabel[entry.architecture]}</Badge>
        {entry.origin === 'adapted' && <Badge><PenLine size={12} aria-hidden />Rewritten from cited sources</Badge>}
      </div>
      {prereqs.length > 0 && (
        <div className="mt-6 rounded-lg border border-line bg-surface p-4 text-sm">
          <p className="font-semibold">Before you start</p>
          <p className="mt-1 text-muted">
            This page builds on{' '}
            {prereqs.map((p, i) => (
              <span key={p.slug}>
                {i > 0 && (i === prereqs.length - 1 ? ' and ' : ', ')}
                <Link to={hrefFor(p)} className="text-accent hover:underline">{p.title}</Link>
              </span>
            ))}
            .
          </p>
        </div>
      )}
    </header>
  )
}
