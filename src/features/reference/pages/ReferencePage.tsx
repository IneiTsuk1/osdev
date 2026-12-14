import { FileCode2 } from 'lucide-react'
import { Link } from 'react-router'
import { referenceCategories } from '@/config/curriculum'
import { site } from '@/config/site'
import { usePageTitle } from '@/hooks/usePageTitle'
import { architectureLabel } from '@/lib/labels'
import { hrefFor, referenceIn } from '@/lib/content'

/** The reference library: exact formats, tables and specifications. */
export default function ReferencePage() {
  usePageTitle('Reference')
  return (
    <div className="max-w-4xl">
      <h1 className="text-3xl font-semibold tracking-tight sm:text-4xl">Reference library</h1>
      <p className="mt-3 max-w-2xl text-lg text-muted">
        Lessons explain why. Reference pages explain exactly how: bit layouts, structures and the rules hardware expects. Each page names the
        architecture it covers and links to its primary sources.
      </p>
      <div className="mt-10 grid gap-5 sm:grid-cols-2">
        {referenceCategories.map((c) => {
          const docs = referenceIn(c.id)
          return (
            <section key={c.id} className="rounded-xl border border-line p-5" aria-labelledby={`ref-${c.id}`}>
              <h2 id={`ref-${c.id}`} className="font-semibold">{c.title}</h2>
              <p className="mt-1 text-sm text-muted">{c.summary}</p>
              {docs.length ? (
                <ul className="mt-3 space-y-1">
                  {docs.map((d) => (
                    <li key={d.slug}>
                      <Link to={hrefFor(d)} className="flex items-center gap-2 rounded-md py-1.5 text-accent hover:underline">
                        <FileCode2 size={15} aria-hidden />
                        {d.title}
                        <span className="text-xs text-muted">{architectureLabel[d.architecture]}</span>
                      </Link>
                    </li>
                  ))}
                </ul>
              ) : (
                <p className="mt-3 text-sm text-muted">
                  Not written yet. Until then, the <a href={site.osdevWiki} className="text-accent hover:underline">OSDev Wiki</a> covers this in depth.
                </p>
              )}
            </section>
          )
        })}
      </div>
    </div>
  )
}
