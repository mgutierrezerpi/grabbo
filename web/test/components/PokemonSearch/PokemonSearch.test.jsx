import { render } from '@testing-library/react'
import { Provider } from 'react-redux'
import { configureStore } from '@reduxjs/toolkit'
import { expect, test, vi } from 'vitest'

import { pokemonSlice } from '@/store/slices'
import { PokemonSearch } from '@/components'

// Mock RTK Query hook
vi.mock('@/services/pokemon', () => ({
  useGetPokemonByNameQuery: () => ({
    data: null,
    error: null,
    isLoading: false,
  }),
  pokemonApi: {
    reducerPath: 'pokemonApi',
    reducer: (state = {}) => state,
    middleware: () => (next) => (action) => next(action),
  },
}))

function renderWithStore(ui) {
  const store = configureStore({
    reducer: {
      pokemon: pokemonSlice.reducer,
    },
  })
  return render(<Provider store={store}>{ui}</Provider>)
}

test('PokemonSearch matches snapshot', () => {
  const { container } = renderWithStore(<PokemonSearch />)
  expect(container).toMatchSnapshot()
})
