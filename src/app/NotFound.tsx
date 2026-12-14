import { Link } from 'react-router'
import { usePageTitle } from '@/hooks/usePageTitle'

export default function NotFound() {
  usePageTitle('Page not found')
  return (
    <div className="mx-auto max-w-xl px-4 py-24 text-center">
      <p className="font-mono text-sm text-accent">#PF: page fault</p>
      <h1 className="mt-2 text-3xl font-semibold">This page is not mapped</h1>
      <p className="mt-3 text-muted">The address you followed does not lead anywhere on this site.</p>
      <Link to="/" className="mt-6 inline-flex min-h-11 items-center rounded-lg bg-accent px-5 font-medium text-accent-fg">Go to the home page</Link>
    </div>
  )
}
