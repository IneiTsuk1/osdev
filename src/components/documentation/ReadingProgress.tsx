import { useEffect, useState } from 'react'

/** How far through the article the reader has scrolled. */
export function ReadingProgress() {
  const [pct, setPct] = useState(0)
  useEffect(() => {
    const article = document.querySelector<HTMLElement>('[data-article]')
    function onScroll() {
      if (!article) return
      const rect = article.getBoundingClientRect()
      const total = rect.height - window.innerHeight * 0.6
      const done = Math.min(1, Math.max(0, (-rect.top + 100) / Math.max(total, 1)))
      setPct(Math.round(done * 100))
    }
    onScroll()
    window.addEventListener('scroll', onScroll, { passive: true })
    window.addEventListener('resize', onScroll)
    return () => {
      window.removeEventListener('scroll', onScroll)
      window.removeEventListener('resize', onScroll)
    }
  }, [])
  return (
    <div className="mt-6">
      <div className="mb-1.5 flex justify-between text-xs text-muted">
        <span>Progress</span>
        <span>{pct}%</span>
      </div>
      <div className="h-1 overflow-hidden rounded-full bg-surface-2" role="progressbar" aria-valuenow={pct} aria-valuemin={0} aria-valuemax={100} aria-label="Reading progress">
        <div className="h-full rounded-full bg-accent transition-[width]" style={{ width: `${pct}%` }} />
      </div>
    </div>
  )
}
