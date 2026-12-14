import { site } from '@/config/site'
import { usePageTitle } from '@/hooks/usePageTitle'

export default function AboutPage() {
  usePageTitle('About')
  return (
    <div className="mx-auto max-w-3xl px-4 py-12 sm:px-6">
      <h1 className="text-3xl font-semibold tracking-tight sm:text-4xl">About {site.name}</h1>
      <div className="article mt-6">
        <p>{site.description}</p>
        <p>
          Operating system development has excellent reference material, but it is written for people who already know what they are looking for.
          This project builds a structured learning path around that material: concepts first, in plain language, with diagrams and working examples,
          then links to the exact technical details.
        </p>
        <h2 id="principles">Principles</h2>
        <ul>
          <li>Beginner-friendly explanations without sacrificing accuracy. A simplification must never be wrong.</li>
          <li>Every technical term is explained before it is used.</li>
          <li>Tutorials and reference are kept separate, and cross-link each other.</li>
          <li>Universal concepts are kept apart from architecture-specific details (x86-64, ARM64, RISC-V).</li>
          <li>Every page lists the sources it was checked against.</li>
        </ul>
        <h2 id="sources">Where the content comes from</h2>
        <p>
          Pages are either <strong>original</strong>, written for this site, or <strong>adapted</strong>: independently rewritten from verified
          references, which are cited at the bottom of the page. We link to the <a href={site.osdevWiki}>OSDev Wiki</a>, specifications and vendor
          manuals rather than copying them.
        </p>
        <p>
          {site.name} is an independent project and is not affiliated with the OSDev Wiki or its community. The source code and content are on{' '}
          <a href={site.repository}>GitHub</a>.
        </p>
        <h2 id="progress">Your data</h2>
        <p>There are no accounts. Your theme and lesson progress are stored only in your own browser.</p>
      </div>
    </div>
  )
}
