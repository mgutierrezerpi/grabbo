import { afterEach, beforeEach, describe, expect, test, vi } from 'vitest'

const STORAGE_KEY = 'grabbo.theme'

function loadSlice() {
  // themeSlice's initial state reads localStorage at module load, so the
  // tests re-import it per case to exercise both the stored and the
  // prefers-color-scheme branches.
  vi.resetModules()
  return import('@/store/slices/themeSlice')
}

describe('themeSlice', () => {
  beforeEach(() => {
    localStorage.clear()
  })
  afterEach(() => {
    localStorage.clear()
    vi.restoreAllMocks()
  })

  test('initial state respects a stored theme', async () => {
    localStorage.setItem(STORAGE_KEY, 'light')
    const { themeSlice } = await loadSlice()
    const state = themeSlice.reducer(undefined, { type: 'unknown' })
    expect(state.mode).toBe('light')
  })

  test('initial state falls back to prefers-color-scheme (dark)', async () => {
    window.matchMedia = vi.fn(() => ({ matches: true }))
    const { themeSlice } = await loadSlice()
    const state = themeSlice.reducer(undefined, { type: 'unknown' })
    expect(state.mode).toBe('dark')
  })

  test('initial state falls back to prefers-color-scheme (light)', async () => {
    window.matchMedia = vi.fn(() => ({ matches: false }))
    const { themeSlice } = await loadSlice()
    const state = themeSlice.reducer(undefined, { type: 'unknown' })
    expect(state.mode).toBe('light')
  })

  test('initial state defaults to light when matchMedia is unavailable', async () => {
    delete window.matchMedia
    const { themeSlice } = await loadSlice()
    const state = themeSlice.reducer(undefined, { type: 'unknown' })
    expect(state.mode).toBe('light')
  })

  test('setTheme writes to state and localStorage', async () => {
    const { themeSlice, setTheme } = await loadSlice()
    const state = themeSlice.reducer({ mode: 'dark' }, setTheme('light'))
    expect(state.mode).toBe('light')
    expect(localStorage.getItem(STORAGE_KEY)).toBe('light')
  })

  test('toggleTheme flips dark -> light and persists', async () => {
    const { themeSlice, toggleTheme } = await loadSlice()
    const state = themeSlice.reducer({ mode: 'dark' }, toggleTheme())
    expect(state.mode).toBe('light')
    expect(localStorage.getItem(STORAGE_KEY)).toBe('light')
  })

  test('toggleTheme flips light -> dark and persists', async () => {
    const { themeSlice, toggleTheme } = await loadSlice()
    const state = themeSlice.reducer({ mode: 'light' }, toggleTheme())
    expect(state.mode).toBe('dark')
    expect(localStorage.getItem(STORAGE_KEY)).toBe('dark')
  })

  test('selectTheme returns the mode', async () => {
    const { selectTheme } = await loadSlice()
    expect(selectTheme({ theme: { mode: 'light' } })).toBe('light')
  })
})
