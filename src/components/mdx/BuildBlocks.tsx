import { BookOpen, CircleCheckBig, Info, Lightbulb, Wrench } from 'lucide-react'
import type { ReactNode } from 'react'
import { Link } from 'react-router'
import { site } from '@/config/site'
import { getEntry, hrefFor } from '@/lib/content'
import type { ContentEntry } from '@/types/content'

/**
 * The explanation panel that sits directly under a code block in the build guide.
 * Put a <What> and a <Why> inside it. It starts open; readers can fold it away.
 */
export function CodeInfo({ title = 'What this code does', children }: { title?: string; children: ReactNode }) {
  return (
    <details open className="code-info not-article group/info my-6 rounded-lg border border-line bg-bg">
      <summary className="flex min-h-11 cursor-pointer list-none items-center gap-2 px-4 py-2 text-sm font-semibold text-accent select-none [&::-webkit-details-marker]:hidden">
        <Info size={16} aria-hidden />
        {title}
        <span className="ml-auto text-xs font-normal text-muted group-open/info:hidden">Show</span>
        <span className="ml-auto hidden text-xs font-normal text-muted group-open/info:inline">Hide</span>
      </summary>
      <div className="space-y-4 border-t border-line px-4 py-4 text-[0.95rem] leading-relaxed">{children}</div>
    </details>
  )
}

function InfoSection({ icon: Icon, label, children }: { icon: typeof Info; label: string; children: ReactNode }) {
  return (
    <div>
      <p className="mb-1.5 flex items-center gap-2 text-xs font-semibold tracking-wide text-muted uppercase">
        <Icon size={14} aria-hidden />
        {label}
      </p>
      <div className="space-y-2 [&_code]:rounded [&_code]:bg-surface-2 [&_code]:px-1 [&_code]:font-mono [&_code]:text-[0.88em] [&_li]:mt-1 [&_ol]:list-decimal [&_ol]:pl-5 [&_ul]:list-disc [&_ul]:pl-5 [&_a]:text-accent [&_a]:underline [&_a]:underline-offset-2">
        {children}
      </div>
    </div>
  )
}

/** Inside <CodeInfo>: what the code is for. */
export function What({ children }: { children: ReactNode }) {
  return <InfoSection icon={Wrench} label="What it's for">{children}</InfoSection>
}

/** Inside <CodeInfo>: why it is written this way. */
export function Why({ children }: { children: ReactNode }) {
  return <InfoSection icon={Lightbulb} label="Why it's built this way">{children}</InfoSection>
}

/** Links from a build step back to the lessons that explain the idea: <LearnMore slugs={['gdt-and-tss']} /> */
export function LearnMore({ slugs, title = 'Learn more in the learning path' }: { slugs: string[]; title?: string }) {
  const entries = slugs.map(getEntry).filter((e): e is ContentEntry => !!e)
  if (!entries.length) return null
  return (
    <aside className="not-article my-6 rounded-lg border border-line bg-surface p-4">
      <p className="mb-3 flex items-center gap-2 text-sm font-semibold">
        <BookOpen size={16} className="text-accent" aria-hidden />
        {title}
      </p>
      {/* Inline styles: the article's own list and link rules would otherwise win. */}
      <ul className="grid gap-2 sm:grid-cols-2" style={{ listStyle: 'none', paddingLeft: 0 }}>
        {entries.map((e) => (
          <li key={e.slug} style={{ marginTop: 0 }}>
            <Link
              to={hrefFor(e)}
              className="block h-full rounded-md border border-line bg-bg px-3 py-2.5 hover:border-accent"
              style={{ textDecoration: 'none', color: 'inherit' }}
            >
              <span className="block text-[0.95rem] font-medium text-accent">{e.title}</span>
              <span className="mt-0.5 line-clamp-2 block text-xs text-muted">{e.description}</span>
            </Link>
          </li>
        ))}
      </ul>
    </aside>
  )
}

/** "Build it and check" box: what the reader should see if the step worked. */
export function Checkpoint({ title = 'Checkpoint', children }: { title?: string; children: ReactNode }) {
  return (
    <section
      className="not-article my-8 rounded-lg border border-line p-5"
      style={{ background: 'color-mix(in srgb, var(--tip) 7%, var(--bg))', borderLeft: '3px solid var(--tip)' }}
    >
      <p className="mb-2 flex items-center gap-2 font-semibold" style={{ color: 'var(--tip)' }}>
        <CircleCheckBig size={17} aria-hidden />
        {title}
      </p>
      <div className="article space-y-3 !text-[0.97rem]">{children}</div>
    </section>
  )
}

/** Link to one file of a build step's example code in the GitHub repository. `path` is relative to examples/build-your-own-os, such as "step-17/src/shell.c". */
export function ExampleFile({ path, children = 'See the whole file on GitHub' }: { path: string; children?: ReactNode }) {
  const href = `${site.repository}/blob/main/examples/build-your-own-os/${path}`
  return (
    <p>
      <a href={href} rel="noreferrer" target="_blank">
        {children}: <code>{path}</code>
      </a>
    </p>
  )
}
