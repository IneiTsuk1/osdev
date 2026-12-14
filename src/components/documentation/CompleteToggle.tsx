import { CheckCircle2, Circle } from 'lucide-react'
import { useProgress } from '@/app/providers/ProgressProvider'
import { cx } from '@/lib/labels'

export function CompleteToggle({ slug, label = 'lesson' }: { slug: string; label?: string }) {
  const { isComplete, setComplete } = useProgress()
  const done = isComplete(slug)
  return (
    <button
      type="button"
      onClick={() => setComplete(slug, !done)}
      aria-pressed={done}
      className={cx(
        'mt-12 inline-flex min-h-11 items-center gap-2 rounded-lg border px-4 font-medium',
        done ? 'border-tip/50 bg-tip/10 text-tip' : 'border-line hover:border-accent hover:text-accent',
      )}
    >
      {done ? <CheckCircle2 size={18} /> : <Circle size={18} />}
      {done ? `${label[0].toUpperCase()}${label.slice(1)} completed` : `Mark ${label} as complete`}
    </button>
  )
}
