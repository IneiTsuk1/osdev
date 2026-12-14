import { Search } from 'lucide-react'
import { useSearchParams } from 'react-router'
import { usePageTitle } from '@/hooks/usePageTitle'
import { SearchResults } from './SearchResults'
import { useSearch } from './useSearch'

export default function SearchPage() {
  const [params, setParams] = useSearchParams()
  const query = params.get('q') ?? ''
  const results = useSearch(query, 30)
  usePageTitle(query ? `Search: ${query}` : 'Search')

  return (
    <div className="mx-auto max-w-3xl px-4 py-10 sm:px-6">
      <h1 className="text-3xl font-semibold tracking-tight">Search</h1>
      <label htmlFor="search-page-input" className="sr-only">Search the documentation</label>
      <div className="mt-6 flex items-center gap-3 rounded-lg border border-line bg-surface px-4 focus-within:ring-2 focus-within:ring-accent">
        <Search size={18} className="text-muted" aria-hidden />
        <input
          id="search-page-input"
          type="search"
          value={query}
          onChange={(e) => setParams(e.target.value ? { q: e.target.value } : {}, { replace: true })}
          placeholder="Search lessons, reference and terms…"
          className="h-12 flex-1 bg-transparent text-base outline-none"
          autoFocus
        />
      </div>
      <p className="mt-4 text-sm text-muted" aria-live="polite">
        {query.trim().length < 2 ? 'Type at least two characters.' : `${results.length} result${results.length === 1 ? '' : 's'}`}
      </p>
      <div className="mt-4">
        <SearchResults results={results} />
      </div>
    </div>
  )
}
