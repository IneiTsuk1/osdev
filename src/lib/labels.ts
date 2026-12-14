import type { Architecture, Difficulty } from '@/types/content'

export const difficultyLabel: Record<Difficulty, string> = {
  beginner: 'Beginner',
  intermediate: 'Intermediate',
  advanced: 'Advanced',
  expert: 'Expert',
}

export const architectureLabel: Record<Architecture, string> = {
  generic: 'All architectures',
  x86: 'x86 (32-bit)',
  'x86-64': 'x86-64',
  arm64: 'ARM64',
  riscv: 'RISC-V',
}

export function cx(...parts: (string | false | null | undefined)[]): string {
  return parts.filter(Boolean).join(' ')
}
