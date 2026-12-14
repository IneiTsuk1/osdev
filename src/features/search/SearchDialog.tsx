import { Search, X } from 'lucide-react'
import { useEffect, useRef, useState } from 'react'
import { useNavigate } from 'react-router'
import { Kbd } from '@/components/ui/Kbd'
import { resultHref, SearchResults } from './SearchResults'
import { useSearch } from './useSearch'

/** Command-palette style search, opened from the header or with Ctrl/Cmd+K or "/". */
export function SearchDialog({ open, onClose }: { open: boolean; onClose: () => void }) {
  const [query, setQuery] = useState('')
  const [active, setActive] = useState(0)
  const results = useSearch(query, 8)
  const input = useRef<HTMLInputElement>(null)
  const dialog = useRef<HTMLDialogElement>(null)
  const navigate = useNavigate()

  useEffect(() => {
    const d = dialog.current
    if (!d) return
    if (open && !d.open) {
      d.showModal()
      input.current?.focus()
    } else if (!open && d.open) d.close()
  }, [open])

  useEffect(() => setActive(0), [query])

  function onKeyDown(e: React.KeyboardEvent) {
    if (e.key === 'ArrowDown') {
      e.preventDefault()
      setActive((a) => Math.min(a + 1, results.length - 1))
    } else if (e.key === 'ArrowUp') {
      e.preventDefault()
      setActive((a) => Math.max(a - 1, 0))
    } else if (e.key === 'Enter') {
      e.preventDefault()
      const r = results[active]
      navigate(r ? resultHref(r) : `/search?q=${encodeURIComponent(query)}`)
      onClose()
    }
  }

  return (
    <dialog
      ref={dialog}
      onClose={onClose}
      onClick={(e) => e.target === dialog.current && onClose()}
      className="m-auto mt-[10vh] w-[min(640px,calc(100vw-32px))] rounded-xl border border-line bg-bg p-0 text-fg shadow-2xl backdrop:bg-black/50 backdrop:backdrop-blur-sm"
      aria-label="Search the documentation"
    >
      <div className="flex items-center gap-3 border-b border-line px-4">
        <Search size={18} className="text-muted" aria-hidden />
        <input
          ref={input}
          id="search-dialog-input"
          value={query}
          onChange={(e) => setQuery(e.target.value)}
          onKeyDown={onKeyDown}
          placeholder="Search lessons, reference and terms…"
          className="h-14 flex-1 bg-transparent text-base outline-none placeholder:text-muted"
          autoComplete="off"
          spellCheck={false}
          aria-controls="search-dialog-results"
        />
        <button type="button" onClick={onClose} className="grid size-9 place-items-center rounded text-muted hover:bg-surface" aria-label="Close search">
          <X size={18} />
        </button>
      </div>
      <div id="search-dialog-results" className="max-h-[60vh] overflow-y-auto p-2">
        {query.trim().length < 2 ? (
          <p className="px-3 py-6 text-center text-sm text-muted">Try “paging”, “bootloader” or “register”.</p>
        ) : results.length ? (
          <SearchResults results={results} active={active} onPick={onClose} />
        ) : (
          <p className="px-3 py-6 text-center text-sm text-muted">Nothing matches “{query}” yet.</p>
        )}
      </div>
      <div className="flex gap-4 border-t border-line px-4 py-2 text-xs text-muted">
        <span><Kbd>↑</Kbd> <Kbd>↓</Kbd> to move</span>
        <span><Kbd>Enter</Kbd> to open</span>
        <span><Kbd>Esc</Kbd> to close</span>
      </div>
    </dialog>
  )
}
