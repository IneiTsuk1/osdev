import mdx from '@mdx-js/rollup'
import rehypeShiki from '@shikijs/rehype'
import tailwindcss from '@tailwindcss/vite'
import react from '@vitejs/plugin-react'
import rehypeSlug from 'rehype-slug'
import remarkFrontmatter from 'remark-frontmatter'
import remarkGfm from 'remark-gfm'
import remarkMdxFrontmatter from 'remark-mdx-frontmatter'
import { fileURLToPath } from 'node:url'
import { defineConfig } from 'vitest/config'
import { contentIndex } from './plugins/content-index.ts'

// VITE_ROUTER=hash builds a copy that works from any static folder
// (used for previews); the default uses clean browser URLs.
const hashBuild = process.env.VITE_ROUTER === 'hash'

export default defineConfig({
  base: hashBuild ? './' : '/',
  resolve: { alias: { '@': fileURLToPath(new URL('./src', import.meta.url)) } },
  plugins: [
    contentIndex(),
    {
      enforce: 'pre',
      ...mdx({
        providerImportSource: '@mdx-js/react',
        remarkPlugins: [remarkFrontmatter, [remarkMdxFrontmatter, { name: 'frontmatter' }], remarkGfm],
        rehypePlugins: [
          rehypeSlug,
          [
            rehypeShiki,
            {
              themes: { light: 'github-light', dark: 'github-dark-dimmed' },
              defaultColor: false,
              addLanguageClass: true,
              // ```c title="src/main.c"  →  <pre title="src/main.c">, shown as the file name.
              parseMetaString: (meta: string) => {
                const title = /title="([^"]+)"/.exec(meta)?.[1]
                return title ? { title } : undefined
              },
            },
          ],
        ],
      }),
    },
    react({ include: /\.(mdx|ts|tsx)$/ }),
    tailwindcss(),
  ],
  test: {
    environment: 'jsdom',
    include: ['tests/unit/**/*.test.{ts,tsx}'],
    setupFiles: ['tests/unit/setup.ts'],
  },
})
