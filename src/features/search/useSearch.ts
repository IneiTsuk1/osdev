import { useMemo } from 'react'
import { allEntries } from '@/lib/content'
import { createSearch, type SearchResult } from './searchEngine'

const search = createSearch(allEntries)

export function useSearch(query: string, limit?: number): SearchResult[] {
  return useMemo(() => search(query, limit), [query, limit])
}
