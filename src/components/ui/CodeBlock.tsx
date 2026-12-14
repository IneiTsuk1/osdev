import { Check, Copy } from 'lucide-react'
import { useRef, useState, type ComponentProps } from 'react'

/**
 * Replaces <pre> in MDX. Shiki has already highlighted the code at build time;
 * this adds the frame, a language label and a copy button.
 */
export function CodeBlock(props: ComponentProps<'pre'> & { title?: string }) {
  const ref = useRef<HTMLPreElement>(null)
  const [copied, setCopied] = useState(false)
  const { title, className, ...rest } = props
  const lang = /language-(\S+)/.exec(String((props.children as { props?: { className?: string } })?.props?.className ?? className ?? ''))?.[1]

  async function copy() {
    try {
      await navigator.clipboard.writeText(ref.current?.innerText ?? '')
      setCopied(true)
      setTimeout(() => setCopied(false), 1500)
    } catch {
      /* clipboard blocked: the code is still selectable */
    }
  }

  return (
    <div className="code-frame not-article group my-6 overflow-hidden rounded-lg border border-line bg-surface">
      <div className="flex items-center justify-between border-b border-line px-4 py-1.5 text-xs text-muted">
        <span className="font-mono">{title ?? lang ?? 'code'}</span>
        <button
          type="button"
          onClick={copy}
          className="inline-flex min-h-8 items-center gap-1.5 rounded px-2 hover:bg-surface-2 hover:text-fg"
          aria-label="Copy code"
        >
          {copied ? <Check size={14} /> : <Copy size={14} />}
          {copied ? 'Copied' : 'Copy'}
        </button>
      </div>
      <pre ref={ref} {...rest} className={`${className ?? ''} overflow-x-auto p-4 font-mono text-[0.86rem] leading-relaxed`} />
    </div>
  )
}
