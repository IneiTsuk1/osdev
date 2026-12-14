import { Outlet } from 'react-router'
import { Sidebar } from './Sidebar'

/** Three-column docs layout: sidebar (desktop), article, and the article's own right rail. */
export function DocumentationLayout() {
  return (
    <div className="mx-auto flex max-w-[1440px] gap-10 px-4 sm:px-6">
      <aside className="sticky top-16 hidden h-[calc(100dvh-4rem)] w-64 shrink-0 overflow-y-auto border-r border-line py-8 pr-4 lg:block">
        <Sidebar />
      </aside>
      <div className="min-w-0 flex-1 py-8 lg:py-10">
        <Outlet />
      </div>
    </div>
  )
}
