import type { Architecture, Difficulty, Section } from '@/types/content'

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

/** How each section is named in the interface. */
export const sectionInfo: Record<Section, { kind: string; name: string; home: string; homeName: string }> = {
  learn: { kind: 'Lesson', name: 'Learn', home: '/learn', homeName: 'the learning path' },
  reference: { kind: 'Reference', name: 'Reference', home: '/reference', homeName: 'the reference library' },
  build: { kind: 'Build step', name: 'Build your OS', home: '/build', homeName: 'the build guide' },
}

export function cx(...parts: (string | false | null | undefined)[]): string {
  return parts.filter(Boolean).join(' ')
}
