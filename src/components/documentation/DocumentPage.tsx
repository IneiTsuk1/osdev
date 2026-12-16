import { MDXProvider } from '@mdx-js/react'
import { useEffect, useState, type ComponentType } from 'react'
import { Link, Navigate, useLocation, useParams } from 'react-router'
import { useProgress } from '@/app/providers/ProgressProvider'
import { movedBuildSteps } from '@/config/redirects'
import { mdxComponents } from '@/components/mdx'
import { usePageTitle } from '@/hooks/usePageTitle'
import { getEntry, loadDocument } from '@/lib/content'
import { sectionInfo } from '@/lib/labels'
import type { Section } from '@/types/content'
import { ArticleHeader } from './ArticleHeader'
import { ArticleNavigation } from './ArticleNavigation'
import { CompleteToggle } from './CompleteToggle'
import { FurtherReading } from './FurtherReading'
import { RelatedArticles } from './RelatedArticles'
import { SourceReferences } from './SourceReferences'
import { TableOfContents } from './TableOfContents'

/** Renders one lesson or reference document from its MDX file and metadata. */
export function DocumentPage({ section }: { section: Section }) {
  const { slug } = useParams()
  const { hash } = useLocation()
  const entry = getEntry(slug)
  const valid = entry && entry.section === section
  const [Content, setContent] = useState<{ slug: string; C: ComponentType<{ components?: Record<string, unknown> }> }>()
  const [failed, setFailed] = useState(false)
  const { visit } = useProgress()
  usePageTitle(entry?.title)

  useEffect(() => {
    if (!valid) return
    let cancelled = false
    setFailed(false)
    loadDocument(entry)
      .then((m) => !cancelled && setContent({ slug: entry.slug, C: m.default }))
      .catch(() => !cancelled && setFailed(true))
    if (section === 'learn') visit(entry.slug)
    return () => {
      cancelled = true
    }
  }, [entry, valid, section, visit])

  const ready = Content?.slug === entry?.slug
  useEffect(() => {
    if (ready && hash) document.getElementById(decodeURIComponent(hash.slice(1)))?.scrollIntoView()
  }, [ready, hash])

  const moved = section === 'build' && slug ? movedBuildSteps[slug] : undefined
  if (!valid && moved) return <Navigate to={`/build/${moved}`} replace />

  if (!valid) {
    return (
      <div className="py-20">
        <h1 className="text-2xl font-semibold">Page not found</h1>
        <p className="mt-2 text-muted">There is no {sectionInfo[section].kind.toLowerCase()} called “{slug}”.</p>
        <Link to={sectionInfo[section].home} className="mt-4 inline-block text-accent hover:underline">Back to {sectionInfo[section].homeName}</Link>
      </div>
    )
  }

  return (
    <div className="flex gap-10">
      <article data-article className="min-w-0 flex-1">
        <ArticleHeader entry={entry} />
        {failed ? (
          <p className="text-danger">This page could not be loaded. Check your connection and refresh.</p>
        ) : ready && Content ? (
          <MDXProvider components={mdxComponents}>
            <div className="article">
              <Content.C />
            </div>
          </MDXProvider>
        ) : (
          <div className="space-y-3" aria-label="Loading">
            {[80, 95, 70, 90].map((w) => <div key={w} className="h-4 animate-pulse rounded bg-surface-2" style={{ width: `${w}%` }} />)}
          </div>
        )}
        {section !== 'reference' && <CompleteToggle slug={entry.slug} label={section === 'build' ? 'step' : 'lesson'} />}
        <RelatedArticles entry={entry} />
        <FurtherReading slug={entry.slug} />
        <SourceReferences entry={entry} />
        <ArticleNavigation entry={entry} />
      </article>
      <aside className="sticky top-24 hidden max-h-[calc(100dvh-7rem)] w-56 shrink-0 self-start overflow-y-auto xl:block">
        {ready && <TableOfContents key={entry.slug} headings={entry.headings} />}
      </aside>
    </div>
  )
}
