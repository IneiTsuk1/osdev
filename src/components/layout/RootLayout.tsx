import { X } from 'lucide-react'
import { useCallback, useEffect, useState } from 'react'
import { Outlet, ScrollRestoration, useLocation } from 'react-router'
import { SearchDialog } from '@/features/search/SearchDialog'
import { Footer } from './Footer'
import { Header } from './Header'
import { Sidebar } from './Sidebar'

/** Shell for every page: header, search dialog, mobile navigation drawer and footer. */
export function RootLayout() {
  const [searchOpen, setSearchOpen] = useState(false)
  const [navOpen, setNavOpen] = useState(false)
  const { pathname } = useLocation()
  const isDocs = pathname.startsWith('/learn') || pathname.startsWith('/reference') || pathname.startsWith('/build')
  const closeSearch = useCallback(() => setSearchOpen(false), [])

  useEffect(() => {
    function onKey(e: KeyboardEvent) {
      const typing = e.target instanceof HTMLElement && /^(INPUT|TEXTAREA|SELECT)$/.test(e.target.tagName)
      if ((e.key === 'k' && (e.metaKey || e.ctrlKey)) || (e.key === '/' && !typing)) {
        e.preventDefault()
        setSearchOpen(true)
      }
    }
    window.addEventListener('keydown', onKey)
    return () => window.removeEventListener('keydown', onKey)
  }, [])

  useEffect(() => setNavOpen(false), [pathname])

  return (
    <div className="flex min-h-dvh flex-col">
      <a href="#main" className="sr-only focus:not-sr-only focus:fixed focus:top-2 focus:left-2 focus:z-50 focus:rounded focus:bg-accent focus:px-3 focus:py-2 focus:text-accent-fg">
        Skip to content
      </a>
      <Header onSearch={() => setSearchOpen(true)} onMenu={() => setNavOpen(true)} showMenu={isDocs} />
      <main id="main" className="flex-1">
        <Outlet />
      </main>
      <Footer />
      <SearchDialog open={searchOpen} onClose={closeSearch} />
      {navOpen && (
        <div className="fixed inset-0 z-40 lg:hidden" role="dialog" aria-modal="true" aria-label="Navigation">
          <div className="absolute inset-0 bg-black/50" onClick={() => setNavOpen(false)} />
          <div className="absolute inset-y-0 left-0 w-[min(320px,85vw)] overflow-y-auto border-r border-line bg-bg p-4">
            <div className="mb-3 flex justify-end">
              <button type="button" onClick={() => setNavOpen(false)} className="grid size-10 place-items-center rounded-md text-muted hover:bg-surface" aria-label="Close navigation">
                <X size={20} />
              </button>
            </div>
            <Sidebar onNavigate={() => setNavOpen(false)} />
          </div>
        </div>
      )}
      <ScrollRestoration />
    </div>
  )
}
