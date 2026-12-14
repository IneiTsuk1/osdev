import { expect, test } from '@playwright/test'

test('home page links into the learning path', async ({ page }) => {
  await page.goto('/')
  await expect(page.getByRole('heading', { level: 1 })).toContainText('Build your own operating system')
  await page.getByRole('link', { name: /start learning/i }).click()
  await expect(page).toHaveURL(/\/learn\/getting-started$/)
  await expect(page.getByRole('heading', { level: 1, name: 'Getting started' })).toBeVisible()
})

test('lesson renders MDX, diagrams and next link', async ({ page }) => {
  await page.goto('/learn/computer-architecture')
  await expect(page.getByRole('heading', { name: 'Buses and addresses' })).toBeVisible()
  await expect(page.locator('figure svg').first()).toBeVisible({ timeout: 15_000 })
  await page.getByRole('link', { name: /Next.*CPU fundamentals/ }).click()
  await expect(page).toHaveURL(/cpu-fundamentals$/)
})

test('fetch-decode-execute model steps through the program', async ({ page }) => {
  await page.goto('/learn/cpu-fundamentals')
  const step = page.getByRole('button', { name: 'Step' })
  for (let i = 0; i < 9; i++) await step.click()
  await expect(page.getByText(/ALU adds 5 \+ 7 = 12/)).toBeVisible()
})

test('search finds a reference page', async ({ page }) => {
  await page.goto('/')
  // Wait for the app to render so the shortcut listener is attached.
  await expect(page.getByRole('button', { name: 'Search the documentation' })).toBeVisible()
  await page.keyboard.press('Control+k')
  await page.getByPlaceholder(/search lessons/i).fill('page fault')
  await page.keyboard.press('Enter')
  await expect(page).toHaveURL(/x86-64-paging|glossary/)
})

test('theme toggle switches and persists', async ({ page }) => {
  await page.goto('/')
  const html = page.locator('html')
  const before = await html.getAttribute('data-theme')
  await page.getByRole('button', { name: /switch to (light|dark) theme/i }).click()
  await expect(html).not.toHaveAttribute('data-theme', before ?? '')
  await page.reload()
  await expect(html).not.toHaveAttribute('data-theme', before ?? '')
})

test('marking a lesson complete updates progress', async ({ page }) => {
  await page.goto('/learn/getting-started')
  await page.getByRole('button', { name: 'Mark lesson as complete' }).click()
  await page.goto('/learn')
  await expect(page.getByText(/^1 of \d+ lessons completed$/)).toBeVisible()
})

for (const theme of ['light', 'dark'] as const) {
  test(`Mermaid diagrams render in the ${theme} theme`, async ({ page }) => {
    await page.emulateMedia({ colorScheme: theme })
    await page.addInitScript((t) => localStorage.setItem('osdev:theme', t), theme)
    await page.goto('/learn/computer-architecture')
    await expect(page.locator('html')).toHaveAttribute('data-theme', theme)
    await expect(page.locator('figure svg').first()).toBeVisible()
    await expect(page.getByText(/Diagram error/)).toHaveCount(0)
  })
}

test('build guide lists the steps and explains each code block', async ({ page }) => {
  await page.goto('/build')
  await expect(page.getByRole('heading', { name: 'Build your own OS', level: 1 })).toBeVisible()
  await page.getByRole('link', { name: /Start: Step 1/ }).click()
  await expect(page).toHaveURL(/\/build\/setup-your-tools/)
  await page.goto('/build/boot-your-kernel')
  await expect(page.getByText('src/main.c', { exact: true }).first()).toBeVisible()
  await expect(page.locator('.code-info').first()).toContainText("Why it's built this way")
  await expect(page.getByRole('link', { name: /Booting with Limine/ }).first()).toBeVisible()
  await page.getByRole('button', { name: /Mark step as complete/ }).click()
  await page.goto('/build')
  await expect(page.getByText(/^1 of \d+ steps completed$/)).toBeVisible()
})

test('resources page lists the books and lessons link to chapters', async ({ page }) => {
  await page.goto('/resources')
  await expect(page.getByRole('heading', { name: 'Operating Systems: Three Easy Pieces' })).toBeVisible()
  await page.goto('/learn/scheduling')
  await expect(page.getByRole('heading', { name: 'Further reading in books' })).toBeVisible()
  await page.getByRole('link', { name: 'Operating Systems: Three Easy Pieces' }).click()
  await expect(page).toHaveURL(/\/resources#ostep/)
})
