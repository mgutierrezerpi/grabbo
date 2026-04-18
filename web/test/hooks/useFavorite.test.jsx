import { describe, expect, test } from 'vitest'
import { renderHook, act } from '@testing-library/react'
import { Provider } from 'react-redux'
import { configureStore } from '@reduxjs/toolkit'

import { useFavorite } from '@/hooks/useFavorite'
import { pokemonSlice } from '@/store/slices'

function createWrapper() {
  const store = configureStore({
    reducer: { pokemon: pokemonSlice.reducer },
  })

  return {
    store,
    wrapper: ({ children }) => <Provider store={store}>{children}</Provider>,
  }
}

describe('useFavorite', () => {
  test('returns isFavorite as false initially', () => {
    const { wrapper } = createWrapper()
    const { result } = renderHook(() => useFavorite('pikachu'), { wrapper })

    expect(result.current.isFavorite).toBe(false)
  })

  test('toggles favorite to true', () => {
    const { wrapper } = createWrapper()
    const { result } = renderHook(() => useFavorite('pikachu'), { wrapper })

    act(() => result.current.toggle())

    expect(result.current.isFavorite).toBe(true)
  })

  test('toggles favorite back to false', () => {
    const { wrapper } = createWrapper()
    const { result } = renderHook(() => useFavorite('pikachu'), { wrapper })

    act(() => result.current.toggle())
    act(() => result.current.toggle())

    expect(result.current.isFavorite).toBe(false)
  })
})
