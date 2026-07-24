import { describe, expect, test } from 'vitest'
import { renderHook, act } from '@testing-library/react'
import { Provider } from 'react-redux'
import { configureStore } from '@reduxjs/toolkit'

import useThemeSync from '@/hooks/useThemeSync'
import { themeSlice, setTheme } from '@/store/slices'

function wrap(store) {
  return function Wrapper({ children }) {
    return <Provider store={store}>{children}</Provider>
  }
}

function makeStore(mode = 'dark') {
  return configureStore({
    reducer: { theme: themeSlice.reducer },
    preloadedState: { theme: { mode } },
  })
}

describe('useThemeSync', () => {
  test('writes dark mode onto <html>', () => {
    const store = makeStore('dark')
    renderHook(() => useThemeSync(), { wrapper: wrap(store) })
    expect(document.documentElement.dataset.theme).toBe('dark')
    expect(document.documentElement.classList.contains('dark')).toBe(true)
  })

  test('writes light mode onto <html>', () => {
    const store = makeStore('light')
    renderHook(() => useThemeSync(), { wrapper: wrap(store) })
    expect(document.documentElement.dataset.theme).toBe('light')
    expect(document.documentElement.classList.contains('dark')).toBe(false)
  })

  test('reacts to redux state changes', () => {
    const store = makeStore('dark')
    renderHook(() => useThemeSync(), { wrapper: wrap(store) })
    act(() => {
      store.dispatch(setTheme('light'))
    })
    expect(document.documentElement.dataset.theme).toBe('light')
    expect(document.documentElement.classList.contains('dark')).toBe(false)
  })
})
