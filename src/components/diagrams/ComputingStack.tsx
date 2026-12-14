import { useState } from 'react'
import { cx } from '@/lib/labels'

interface Layer {
  id: string
  name: string
  examples: string
  parts?: string[]
  detail: string
  mode: 'user' | 'kernel' | 'boot' | 'hardware'
}

// Top to bottom, as drawn.
const layers: Layer[] = [
  { id: 'apps', name: 'Applications', examples: 'Browsers, editors, games, command-line tools', detail: 'The programs people actually use. They cannot touch hardware directly; everything goes through the layers below.', mode: 'user' },
  { id: 'services', name: 'System services', examples: 'init, login, background daemons', detail: 'Long-running programs that start the system, manage logins, networking and other shared jobs. They are ordinary user programs with extra permissions.', mode: 'user' },
  { id: 'libs', name: 'System libraries', examples: 'The C library (libc), POSIX APIs', detail: 'Friendly functions like fopen() and printf(). Inside, they turn requests into system calls to the kernel.', mode: 'user' },
  { id: 'kernel', name: 'Kernel', examples: 'The part you will build first', parts: ['Scheduler', 'Memory manager', 'Drivers', 'File systems', 'Network stack'], detail: 'The privileged core. It decides which program runs, who owns which memory, and how every device is used. It is the only layer that talks to hardware directly.', mode: 'kernel' },
  { id: 'boot', name: 'Bootloader', examples: 'GRUB, Limine, systemd-boot', detail: 'Runs once at start-up. It finds the kernel on disk, loads it into memory, tells it about the machine and jumps to it. Then it is gone.', mode: 'boot' },
  { id: 'fw', name: 'Firmware', examples: 'BIOS or UEFI', detail: 'Code stored on the motherboard. It runs first at power-on, sets up the hardware and starts a bootloader.', mode: 'boot' },
  { id: 'hw', name: 'Hardware', examples: 'CPU, RAM, storage, network card, screen, keyboard', parts: ['CPU', 'RAM', 'Storage', 'Network card'], detail: 'The physical machine. It only understands machine instructions and electrical signals on its buses.', mode: 'hardware' },
]

const modeStyle: Record<Layer['mode'], string> = {
  user: 'border-line bg-surface',
  kernel: 'border-accent bg-accent-soft',
  boot: 'border-line bg-surface-2',
  hardware: 'border-fg/30 bg-fg/[0.06]',
}

/** The layers of a computer system, from hardware up to applications. Click a layer for details. */
export function ComputingStack() {
  const [selected, setSelected] = useState('kernel')
  const current = layers.find((l) => l.id === selected)!

  return (
    <figure className="not-article my-8">
      <div className="grid gap-4 rounded-xl border border-line p-4 sm:p-5 md:grid-cols-[minmax(0,1.4fr)_minmax(0,1fr)]">
        <div className="relative">
          <ol className="space-y-1.5" aria-label="Layers of a computer system, top to bottom">
            {layers.map((l) => (
              <li key={l.id}>
                {l.id === 'kernel' && (
                  <p className="my-2 flex items-center gap-2 text-xs font-medium text-accent">
                    <span className="h-px flex-1 border-t border-dashed border-accent" />
                    system calls cross here: user mode above, kernel mode below
                    <span className="h-px flex-1 border-t border-dashed border-accent" />
                  </p>
                )}
                <button
                  type="button"
                  onClick={() => setSelected(l.id)}
                  aria-pressed={selected === l.id}
                  className={cx(
                    'w-full rounded-lg border px-4 py-2.5 text-left transition-shadow',
                    modeStyle[l.mode],
                    selected === l.id ? 'ring-2 ring-accent' : 'hover:ring-1 hover:ring-muted/40',
                  )}
                >
                  <span className="flex flex-wrap items-baseline justify-between gap-x-3">
                    <span className="font-semibold">{l.name}</span>
                    <span className="text-xs text-muted">{l.examples}</span>
                  </span>
                  {l.parts && (
                    <span className="mt-2 flex flex-wrap gap-1.5">
                      {l.parts.map((p) => (
                        <span key={p} className="rounded border border-line bg-bg px-2 py-0.5 text-xs">{p}</span>
                      ))}
                    </span>
                  )}
                </button>
              </li>
            ))}
          </ol>
        </div>
        <div className="rounded-lg bg-surface p-4" aria-live="polite">
          <p className="text-xs font-medium text-muted">
            {current.mode === 'user' ? 'Runs in user mode' : current.mode === 'kernel' ? 'Runs in kernel mode' : current.mode === 'boot' ? 'Runs only while starting up' : 'Physical'}
          </p>
          <p className="mt-1 text-lg font-semibold">{current.name}</p>
          <p className="mt-2 text-[0.95rem] leading-relaxed text-muted">{current.detail}</p>
          {current.id === 'kernel' && (
            <p className="mt-3 rounded-md border border-accent/40 p-3 text-sm">Your OS project starts here. Everything above it comes later; everything below it already exists.</p>
          )}
        </div>
      </div>
      <figcaption className="mt-2 text-center text-sm text-muted">The layers of a computer system. Select a layer to see what it does.</figcaption>
    </figure>
  )
}
