import { AlertTriangle, Info, Lightbulb, OctagonAlert, Pin } from 'lucide-react'
import type { ReactNode } from 'react'

export type CalloutType = 'note' | 'tip' | 'warning' | 'danger' | 'remember'

const styles: Record<CalloutType, { icon: typeof Info; color: string; label: string }> = {
  note: { icon: Info, color: 'var(--note)', label: 'Note' },
  tip: { icon: Lightbulb, color: 'var(--tip)', label: 'Tip' },
  warning: { icon: AlertTriangle, color: 'var(--warn)', label: 'Watch out' },
  danger: { icon: OctagonAlert, color: 'var(--danger)', label: 'Danger' },
  remember: { icon: Pin, color: 'var(--accent)', label: 'Remember' },
}

/** Highlighted aside for notes, tips, warnings and key takeaways. */
export function Callout({ type = 'note', title, children }: { type?: CalloutType; title?: string; children: ReactNode }) {
  const s = styles[type]
  const Icon = s.icon
  return (
    <aside
      className="not-article my-6 rounded-lg border border-line p-4 text-[0.97rem] leading-relaxed"
      style={{ background: `color-mix(in srgb, ${s.color} 7%, var(--bg))`, borderLeft: `3px solid ${s.color}` }}
    >
      <p className="mb-1.5 flex items-center gap-2 font-semibold" style={{ color: s.color }}>
        <Icon size={17} aria-hidden />
        {title ?? s.label}
      </p>
      <div className="space-y-2 [&_code]:rounded [&_code]:bg-surface-2 [&_code]:px-1 [&_code]:font-mono [&_code]:text-[0.88em]">{children}</div>
    </aside>
  )
}
