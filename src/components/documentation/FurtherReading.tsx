import { Library } from 'lucide-react'
import { Link } from 'react-router'
import { bookById, furtherReading } from '@/config/resources'

/** Book chapters that go deeper into a page's topic, from src/config/resources.ts. */
export function FurtherReading({ slug }: { slug: string }) {
  const readings = furtherReading[slug]
  if (!readings?.length) return null
  return (
    <section aria-labelledby="reading-heading" className="mt-12">
      <h2 id="reading-heading" className="mb-1 flex items-center gap-2 text-lg font-semibold">
        <Library size={18} className="text-accent" aria-hidden />
        Further reading in books
      </h2>
      <p className="mb-4 text-sm text-muted">
        Want the theory in more depth? These chapters cover the same topic. See <Link to="/resources" className="text-accent hover:underline">Resources</Link> for the full book details.
      </p>
      <ul className="space-y-3">
        {readings.map((r) => {
          const book = bookById(r.book)
          return (
            <li key={r.book} className="rounded-lg border border-line p-4">
              <p className="text-[0.95rem]">
                <Link to={`/resources#${book.id}`} className="font-medium hover:text-accent">{book.title}</Link>
                <span className="text-muted"> ({book.short}, {book.edition}){book.free && ' · free online'}</span>
              </p>
              <ul className="mt-1.5 list-disc space-y-0.5 pl-5 text-sm text-muted">
                {r.parts.map((p) => <li key={p}>{p}</li>)}
              </ul>
            </li>
          )
        })}
      </ul>
    </section>
  )
}
