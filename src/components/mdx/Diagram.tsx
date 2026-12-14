import { useEffect, useId, useState } from 'react'
import { useTheme } from '@/app/providers/ThemeProvider'

/**
 * A Mermaid diagram written as text in MDX:
 *   <Diagram caption="..." chart={`flowchart LR; A-->B`} />
 * Mermaid is large, so it is only downloaded on pages that use a diagram.
 */
export function Diagram({ chart, caption }: { chart: string; caption?: string }) {
  const { resolved } = useTheme()
  const id = 'mmd-' + useId().replace(/[^a-zA-Z0-9]/g, '')
  const [svg, setSvg] = useState<string>()
  const [error, setError] = useState<string>()

  useEffect(() => {
    let cancelled = false
    import('mermaid')
      .then(async ({ default: mermaid }) => {
        const css = getComputedStyle(document.documentElement)
        const v = (n: string) => css.getPropertyValue(n).trim()
        mermaid.initialize({
          startOnLoad: false,
          securityLevel: 'strict',
          theme: 'base',
          fontFamily: 'Inter Variable, system-ui, sans-serif',
          themeVariables: {
            darkMode: resolved === 'dark',
            background: v('--bg'),
            primaryColor: v('--surface-2'),
            primaryTextColor: v('--fg'),
            primaryBorderColor: v('--accent'),
            lineColor: v('--muted'),
            secondaryColor: v('--accent-soft'),
            tertiaryColor: v('--surface'),
            edgeLabelBackground: v('--surface'),
            clusterBkg: v('--bg'),
            clusterBorder: v('--line'),
            noteBkgColor: v('--surface'),
            noteTextColor: v('--fg'),
            actorBkg: v('--surface-2'),
            actorBorder: v('--accent'),
            actorTextColor: v('--fg'),
            signalColor: v('--fg'),
            signalTextColor: v('--fg'),
            fontSize: '15px',
          },
        })
        const { svg } = await mermaid.render(`${id}-${resolved}`, chart.trim())
        if (!cancelled) setSvg(svg)
      })
      .catch((e: unknown) => !cancelled && setError(e instanceof Error ? e.message : String(e)))
    return () => {
      cancelled = true
    }
  }, [chart, resolved, id])

  return (
    <figure className="not-article my-8">
      <div className="overflow-x-auto rounded-lg border border-line bg-surface p-4 [&_svg]:mx-auto [&_svg]:h-auto [&_svg]:max-w-full">
        {error ? (
          <pre className="text-sm text-danger">Diagram error: {error}</pre>
        ) : svg ? (
          <div dangerouslySetInnerHTML={{ __html: svg }} />
        ) : (
          <div className="h-40 animate-pulse rounded bg-surface-2" aria-label="Loading diagram" />
        )}
      </div>
      {caption && <figcaption className="mt-2 text-center text-sm text-muted">{caption}</figcaption>}
    </figure>
  )
}
