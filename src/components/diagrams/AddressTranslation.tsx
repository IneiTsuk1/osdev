import { useId, useState } from 'react'

const parts = [
  { name: 'PML4 index', bits: [47, 39] as const },
  { name: 'PDPT index', bits: [38, 30] as const },
  { name: 'Page directory index', bits: [29, 21] as const },
  { name: 'Page table index', bits: [20, 12] as const },
  { name: 'Offset', bits: [11, 0] as const },
]

function field(x: bigint, hi: number, lo: number): bigint {
  return (x >> BigInt(lo)) & ((1n << BigInt(hi - lo + 1)) - 1n)
}

/** Splits an x86-64 virtual address into its 4-level paging indexes. */
export function AddressTranslation({ initial = '0xFFFF800000201ABC' }: { initial?: string }) {
  const [value, setValue] = useState(initial)
  const id = useId()
  const clean = value.trim().replace(/^0x/i, '').replace(/[_\s]/g, '')
  const valid = /^[0-9a-f]{1,16}$/i.test(clean)
  const x = valid ? BigInt('0x' + clean) : 0n
  const top = field(x, 63, 47)
  const canonical = top === 0n || top === (1n << 17n) - 1n

  return (
    <figure className="not-article my-8 rounded-xl border border-line p-4 sm:p-5">
      <label htmlFor={id} className="text-sm font-semibold">Try an address (hex, 64-bit)</label>
      <input
        id={id}
        value={value}
        onChange={(e) => setValue(e.target.value)}
        spellCheck={false}
        autoComplete="off"
        className="mt-2 h-11 w-full rounded-lg border border-line bg-surface px-3 font-mono text-base outline-none focus:ring-2 focus:ring-accent"
      />
      {!valid ? (
        <p className="mt-3 text-sm text-danger">Enter up to 16 hexadecimal digits, for example 0x00007FFFFFFFE000.</p>
      ) : (
        <>
          <div className="mt-4 grid grid-cols-2 gap-2 sm:grid-cols-6">
            <div className="rounded-lg border border-line bg-surface-2 p-3 sm:col-span-1">
              <p className="text-xs text-muted">Bits 63–48</p>
              <p className="font-mono text-sm">{canonical ? 'sign copy' : 'invalid'}</p>
            </div>
            {parts.map((p) => {
              const v = field(x, p.bits[0], p.bits[1])
              return (
                <div key={p.name} className="rounded-lg border border-accent/40 bg-accent-soft p-3">
                  <p className="text-xs text-muted">{p.name}</p>
                  <p className="font-mono text-lg font-semibold">{v.toString()}</p>
                  <p className="text-xs text-muted">bits {p.bits[0]}–{p.bits[1]}</p>
                </div>
              )
            })}
          </div>
          <p className="mt-3 text-sm leading-relaxed" aria-live="polite">
            {canonical
              ? `The MMU reads entry ${field(x, 47, 39)} of the PML4, then entry ${field(x, 38, 30)} of that PDPT, entry ${field(x, 29, 21)} of that page directory and entry ${field(x, 20, 12)} of that page table, then adds the offset ${field(x, 11, 0)} (0x${field(x, 11, 0).toString(16).toUpperCase()}) inside the 4 KiB page.`
              : 'Not canonical: bits 63–48 must all equal bit 47. Using this address raises a general protection fault (or a stack fault for stack accesses) before any page table is read.'}
          </p>
        </>
      )}
      <figcaption className="mt-3 text-sm text-muted">4-level paging with 4 KiB pages. Each index is 9 bits, choosing one of 512 entries.</figcaption>
    </figure>
  )
}
