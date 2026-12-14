// Rough, typical figures for a modern desktop. They are for intuition, not measurement.
const levels = [
  { name: 'Registers', size: 'a few hundred bytes', latency: 'under 1 ns', ns: 0.3 },
  { name: 'L1 cache', size: '32–64 KiB per core', latency: 'about 1 ns', ns: 1 },
  { name: 'L2 cache', size: '256 KiB–2 MiB per core', latency: 'about 3–5 ns', ns: 4 },
  { name: 'L3 cache', size: '8–64 MiB shared', latency: 'about 10–20 ns', ns: 15 },
  { name: 'RAM', size: '8–64 GiB', latency: 'about 60–100 ns', ns: 80 },
  { name: 'SSD (NVMe)', size: '0.5–4 TB', latency: 'about 20–100 µs', ns: 50_000 },
  { name: 'Hard disk', size: '1–20 TB', latency: 'about 5–10 ms', ns: 7_000_000 },
]

const max = Math.log10(levels[levels.length - 1].ns) + 1

/** Memory levels from fastest/smallest to slowest/largest, on a logarithmic bar scale. */
export function MemoryHierarchy() {
  return (
    <figure className="not-article my-8 rounded-xl border border-line p-4 sm:p-5">
      <div className="mb-3 flex justify-between text-xs text-muted">
        <span>Faster, smaller, closer to the CPU</span>
        <span>Bar length: time to fetch data (log scale)</span>
      </div>
      <ul className="space-y-2.5">
        {levels.map((l) => (
          <li key={l.name} className="grid grid-cols-[7.5rem_minmax(0,1fr)] items-center gap-3 sm:grid-cols-[9rem_minmax(0,1fr)]">
            <span>
              <span className="block text-sm font-semibold">{l.name}</span>
              <span className="block text-xs text-muted">{l.size}</span>
            </span>
            <span className="flex items-center gap-2">
              <span className="h-5 rounded bg-accent/80" style={{ width: `${Math.max(3, ((Math.log10(l.ns) + 1) / max) * 70)}%` }} />
              <span className="shrink-0 text-xs text-muted">{l.latency}</span>
            </span>
          </li>
        ))}
      </ul>
      <figcaption className="mt-4 text-sm text-muted">
        Rough, typical figures for a modern desktop; real numbers vary by machine. Each step down is larger and slower, which is why caches exist.
      </figcaption>
    </figure>
  )
}
