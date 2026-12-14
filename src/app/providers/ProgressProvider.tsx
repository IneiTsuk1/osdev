import { createContext, useCallback, useContext, useMemo, useState, type ReactNode } from 'react'
import { readJSON, writeJSON } from '@/lib/storage'

interface ProgressState {
  completed: string[]
  lastVisited?: string
}

interface ProgressContextValue extends ProgressState {
  isComplete: (slug: string) => boolean
  setComplete: (slug: string, done: boolean) => void
  visit: (slug: string) => void
  reset: () => void
}

const KEY = 'osdev:progress'
const ProgressContext = createContext<ProgressContextValue | null>(null)

/** Reading progress, kept in this browser only. No account or backend needed. */
export function ProgressProvider({ children }: { children: ReactNode }) {
  const [state, setState] = useState<ProgressState>(() => readJSON<ProgressState>(KEY, { completed: [] }))

  const update = useCallback((fn: (s: ProgressState) => ProgressState) => {
    setState((s) => {
      const next = fn(s)
      writeJSON(KEY, next)
      return next
    })
  }, [])

  const setComplete = useCallback(
    (slug: string, done: boolean) =>
      update((s) => ({
        ...s,
        completed: done ? [...new Set([...s.completed, slug])] : s.completed.filter((x) => x !== slug),
      })),
    [update],
  )
  const visit = useCallback((slug: string) => update((s) => (s.lastVisited === slug ? s : { ...s, lastVisited: slug })), [update])
  const reset = useCallback(() => update(() => ({ completed: [] })), [update])

  const value = useMemo(
    () => ({ ...state, isComplete: (slug: string) => state.completed.includes(slug), setComplete, visit, reset }),
    [state, setComplete, visit, reset],
  )
  return <ProgressContext.Provider value={value}>{children}</ProgressContext.Provider>
}

export function useProgress(): ProgressContextValue {
  const ctx = useContext(ProgressContext)
  if (!ctx) throw new Error('useProgress must be used inside ProgressProvider')
  return ctx
}
