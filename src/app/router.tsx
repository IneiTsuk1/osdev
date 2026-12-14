import { createBrowserRouter, createHashRouter, type RouteObject } from 'react-router'
import { DocumentationLayout } from '@/components/layout/DocumentationLayout'
import { RootLayout } from '@/components/layout/RootLayout'
import { DocumentPage } from '@/components/documentation/DocumentPage'
import AboutPage from '@/features/about/AboutPage'
import BuildPage from '@/features/build/BuildPage'
import GlossaryPage from '@/features/glossary/GlossaryPage'
import HomePage from '@/features/home/HomePage'
import LearnPage from '@/features/learning/pages/LearnPage'
import ReferencePage from '@/features/reference/pages/ReferencePage'
import ResourcesPage from '@/features/resources/ResourcesPage'
import SearchPage from '@/features/search/SearchPage'
import NotFound from './NotFound'

export const routes: RouteObject[] = [
  {
    Component: RootLayout,
    children: [
      { index: true, Component: HomePage },
      {
        Component: DocumentationLayout,
        children: [
          { path: 'learn', Component: LearnPage },
          { path: 'learn/:slug', element: <DocumentPage section="learn" /> },
          { path: 'build', Component: BuildPage },
          { path: 'build/:slug', element: <DocumentPage section="build" /> },
          { path: 'reference', Component: ReferencePage },
          { path: 'reference/:slug', element: <DocumentPage section="reference" /> },
        ],
      },
      { path: 'glossary', Component: GlossaryPage },
      { path: 'resources', Component: ResourcesPage },
      { path: 'search', Component: SearchPage },
      { path: 'about', Component: AboutPage },
      { path: '*', Component: NotFound },
    ],
  },
]

// Hash routing lets a build run from any static folder (previews); browser routing gives clean URLs in production.
export const router = import.meta.env.VITE_ROUTER === 'hash' ? createHashRouter(routes) : createBrowserRouter(routes)
