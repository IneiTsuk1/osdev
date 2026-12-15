import type { MDXComponents } from 'mdx/types'
import { Link } from 'react-router'
import { AddressTranslation } from '@/components/diagrams/AddressTranslation'
import { ComputingStack } from '@/components/diagrams/ComputingStack'
import { FetchDecodeExecute } from '@/components/diagrams/FetchDecodeExecute'
import { MemoryHierarchy } from '@/components/diagrams/MemoryHierarchy'
import { Callout } from '@/components/ui/Callout'
import { CodeBlock } from '@/components/ui/CodeBlock'
import { Checkpoint, CodeInfo, ExampleFile, LearnMore, What, Why } from './BuildBlocks'
import { Diagram } from './Diagram'
import { LearningObjectives, PracticalExample, Steps, Summary, Terminology } from './LessonBlocks'
import { Term } from './Term'

/** Every component an MDX document can use without importing it. */
export const mdxComponents: MDXComponents = {
  pre: CodeBlock,
  a: ({ href = '', ...props }) =>
    href.startsWith('/') ? <Link to={href} {...props} /> : <a href={href} rel="noreferrer" {...props} />,
  table: (props) => (
    <div className="not-article my-6 overflow-x-auto">
      <table {...props} className="article-table" />
    </div>
  ),
  Callout,
  CodeInfo,
  What,
  Why,
  LearnMore,
  ExampleFile,
  Checkpoint,
  Diagram,
  Term,
  LearningObjectives,
  PracticalExample,
  Steps,
  Terminology,
  Summary,
  ComputingStack,
  FetchDecodeExecute,
  MemoryHierarchy,
  AddressTranslation,
}
