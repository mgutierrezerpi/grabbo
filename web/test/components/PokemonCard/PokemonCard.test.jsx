import { render } from '@testing-library/react'
import { Provider } from 'react-redux'
import { configureStore } from '@reduxjs/toolkit'
import { expect, test, vi } from 'vitest'

import { pokemonSlice } from '@/store/slices'
import { PokemonCard } from '@/components'

// Mock RTK Query hook
vi.mock('@/services/pokemon', () => ({
  useGetPokemonByNameQuery: () => ({
    data: {
      species: { name: 'bulbasaur' },
      sprites: { front_shiny: 'https://example.com/bulbasaur.png' },
    },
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

test('PokemonCard matches snapshot', () => {
  const { container } = renderWithStore(<PokemonCard name="bulbasaur" />)
  expect(container).toMatchSnapshot()
})
