import { Pause, Play, RotateCcw, StepForward } from 'lucide-react'
import { useEffect, useState } from 'react'
import { cx } from '@/lib/labels'

// A deliberately tiny, made-up CPU for teaching. Not any real instruction set.
type Instr =
  | { op: 'LOAD'; reg: 'A' | 'B'; value: number }
  | { op: 'ADD' }
  | { op: 'STORE'; addr: number }
  | { op: 'HALT' }

const program: Instr[] = [
  { op: 'LOAD', reg: 'A', value: 5 },
  { op: 'LOAD', reg: 'B', value: 7 },
  { op: 'ADD' },
  { op: 'STORE', addr: 6 },
  { op: 'HALT' },
]

const text = (i: Instr) =>
  i.op === 'LOAD' ? `LOAD ${i.reg}, ${i.value}` : i.op === 'ADD' ? 'ADD A, B' : i.op === 'STORE' ? `STORE A, [${i.addr}]` : 'HALT'

type Phase = 'fetch' | 'decode' | 'execute'
interface State {
  pc: number
  ir: Instr | null
  a: number
  b: number
  mem6: number | null
  phase: Phase
  halted: boolean
  note: string
}

const initial: State = { pc: 0, ir: null, a: 0, b: 0, mem6: null, phase: 'fetch', halted: false, note: 'Press Step to fetch the first instruction.' }

function step(s: State): State {
  if (s.halted) return s
  if (s.phase === 'fetch') {
    const ir = program[s.pc]
    return { ...s, ir, pc: s.pc + 1, phase: 'decode', note: `Fetch: read the instruction at address ${s.pc} into the instruction register, and move the program counter on to ${s.pc + 1}.` }
  }
  const ir = s.ir!
  if (s.phase === 'decode') {
    const what =
      ir.op === 'LOAD' ? `put the number ${ir.value} into register ${ir.reg}` :
      ir.op === 'ADD' ? 'add register B to register A using the ALU' :
      ir.op === 'STORE' ? `copy register A out to memory address ${ir.addr}` : 'stop'
    return { ...s, phase: 'execute', note: `Decode: the control unit works out that “${text(ir)}” means: ${what}.` }
  }
  const next = { ...s, phase: 'fetch' as Phase }
  switch (ir.op) {
    case 'LOAD':
      return { ...next, [ir.reg.toLowerCase()]: ir.value, note: `Execute: register ${ir.reg} now holds ${ir.value}.` } as State
    case 'ADD':
      return { ...next, a: s.a + s.b, note: `Execute: the ALU adds ${s.a} + ${s.b} = ${s.a + s.b} and writes it back to A.` }
    case 'STORE':
      return { ...next, mem6: s.a, note: `Execute: the value ${s.a} travels over the bus and is written to memory address ${ir.addr}.` }
    case 'HALT':
      return { ...s, halted: true, note: 'Execute: HALT. The CPU stops. A real CPU would keep going, or sleep until an interrupt wakes it.' }
  }
}

function Unit({ label, value, on }: { label: string; value: string; on: boolean }) {
  return (
    <div className={cx('rounded-lg border p-3 transition-colors', on ? 'border-accent bg-accent-soft' : 'border-line bg-bg')}>
      <p className="text-xs text-muted">{label}</p>
      <p className="mt-0.5 font-mono text-lg font-semibold">{value}</p>
    </div>
  )
}

/** Step through a tiny program to watch the fetch-decode-execute cycle. */
export function FetchDecodeExecute() {
  const [s, setS] = useState(initial)
  const [playing, setPlaying] = useState(false)

  useEffect(() => {
    if (!playing) return
    if (s.halted) {
      setPlaying(false)
      return
    }
    const t = setTimeout(() => setS(step), 1300)
    return () => clearTimeout(t)
  }, [playing, s])

  const op = s.ir?.op
  const executing = s.phase === 'fetch' && s.ir // just finished execute
  return (
    <figure className="not-article my-8 rounded-xl border border-line p-4 sm:p-5">
      <div className="flex flex-wrap items-center gap-2">
        {(['fetch', 'decode', 'execute'] as Phase[]).map((p) => {
          const shown = s.halted ? 'execute' : s.ir === null ? null : s.phase === 'fetch' ? 'execute' : s.phase === 'decode' ? 'fetch' : 'decode'
          return (
            <span key={p} className={cx('rounded-full border px-3 py-1 text-sm capitalize', shown === p ? 'border-accent bg-accent text-accent-fg' : 'border-line text-muted')}>
              {p}
            </span>
          )
        })}
        <span className="ml-auto flex gap-2">
          <button type="button" onClick={() => setS(step)} disabled={s.halted} className="inline-flex min-h-10 items-center gap-1.5 rounded-lg bg-accent px-3 text-sm font-medium text-accent-fg disabled:opacity-40">
            <StepForward size={16} aria-hidden />Step
          </button>
          <button type="button" onClick={() => setPlaying(!playing)} disabled={s.halted} className="inline-flex min-h-10 items-center gap-1.5 rounded-lg border border-line px-3 text-sm disabled:opacity-40" aria-pressed={playing}>
            {playing ? <Pause size={16} aria-hidden /> : <Play size={16} aria-hidden />}
            {playing ? 'Pause' : 'Play'}
          </button>
          <button type="button" onClick={() => { setPlaying(false); setS(initial) }} className="grid size-10 place-items-center rounded-lg border border-line" aria-label="Reset">
            <RotateCcw size={16} />
          </button>
        </span>
      </div>

      <div className="mt-4 grid gap-4 md:grid-cols-[minmax(0,1fr)_minmax(0,1.2fr)]">
        <div>
          <p className="mb-2 text-sm font-semibold">Memory</p>
          <ol className="overflow-hidden rounded-lg border border-line font-mono text-sm">
            {[...program.map(text), '', ''].slice(0, 7).map((t, addr) => {
              const data = addr === 6
              return (
                <li key={addr} className={cx('flex gap-3 border-b border-line px-3 py-1.5 last:border-0', !s.halted && s.phase === 'decode' && s.pc - 1 === addr && 'bg-accent-soft', data && executing && op === 'STORE' && 'bg-accent-soft')}>
                  <span className="w-4 text-muted">{addr}</span>
                  <span className="flex-1">{data ? (s.mem6 ?? '·') : t || '·'}</span>
                  {!data && addr === s.pc && !s.halted && <span className="text-xs text-accent">← PC</span>}
                </li>
              )
            })}
          </ol>
        </div>
        <div>
          <p className="mb-2 text-sm font-semibold">CPU</p>
          <div className="grid grid-cols-2 gap-2">
            <Unit label="Program counter (PC)" value={String(s.pc)} on={s.phase === 'decode'} />
            <Unit label="Instruction register" value={s.ir ? text(s.ir) : '—'} on={s.phase === 'execute'} />
            <Unit label="Register A" value={String(s.a)} on={!!executing && (op === 'ADD' || (s.ir?.op === 'LOAD' && s.ir.reg === 'A'))} />
            <Unit label="Register B" value={String(s.b)} on={!!executing && s.ir?.op === 'LOAD' && s.ir.reg === 'B'} />
          </div>
          <div className={cx('mt-2 rounded-lg border p-3 text-sm', executing && op === 'ADD' ? 'border-accent bg-accent-soft' : 'border-line')}>
            <span className="font-semibold">ALU</span> <span className="text-muted">does the arithmetic</span>
          </div>
          <p className="mt-3 min-h-[4.5rem] rounded-lg bg-surface p-3 text-[0.95rem] leading-relaxed" aria-live="polite">{s.note}</p>
        </div>
      </div>
      <figcaption className="mt-3 text-sm text-muted">A made-up teaching CPU with two registers, running a five-instruction program that adds 5 and 7.</figcaption>
    </figure>
  )
}
