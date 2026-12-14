import type { ReactNode } from 'react'
import { difficultyLabel } from '@/lib/labels'
import type { Difficulty } from '@/types/content'

export function Badge({ children, className = '' }: { children: ReactNode; className?: string }) {
  return (
    <span className={`inline-flex items-center gap-1.5 rounded-full border border-line bg-surface px-2.5 py-0.5 text-xs font-medium text-muted ${className}`}>
      {children}
    </span>
  )
}

export function DifficultyBadge({ level }: { level: Difficulty }) {
  return (
    <Badge>
      <span className="size-1.5 rounded-full" style={{ background: `var(--${level})` }} aria-hidden />
      {difficultyLabel[level]}
    </Badge>
  )
}
