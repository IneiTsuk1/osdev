import { Link } from 'react-router'
import { site } from '@/config/site'

export function Footer() {
  return (
    <footer className="border-t border-line bg-surface">
      <div className="mx-auto flex max-w-[1440px] flex-wrap items-start justify-between gap-6 px-4 py-10 text-sm text-muted sm:px-6">
        <div className="max-w-md space-y-2">
          <p className="font-medium text-fg">{site.name}</p>
          <p>{site.tagline}</p>
          <p>
            An independent project. Technical details are checked against the{' '}
            <a href={site.osdevWiki} className="text-accent hover:underline">OSDev Wiki</a> and vendor manuals, and every page lists its
            sources.
          </p>
        </div>
        <nav aria-label="Footer" className="flex flex-wrap gap-x-6 gap-y-2">
          <Link to="/learn" className="hover:text-fg">Learn</Link>
          <Link to="/reference" className="hover:text-fg">Reference</Link>
          <Link to="/glossary" className="hover:text-fg">Glossary</Link>
          <Link to="/resources" className="hover:text-fg">Resources</Link>
          <Link to="/about" className="hover:text-fg">About</Link>
          <a href={site.repository} className="hover:text-fg">GitHub</a>
        </nav>
      </div>
    </footer>
  )
}
