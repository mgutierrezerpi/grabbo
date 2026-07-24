import { createSlice } from '@reduxjs/toolkit'

const initialState = {
  favorites: [],
  searchTerm: '',
}

export const pokemonSlice = createSlice({
  name: 'pokemon',
  initialState,
  reducers: {
    toggleFavorite: (state, action) => {
      const name = action.payload
      const index = state.favorites.indexOf(name)
      if (index === -1) {
        state.favorites.push(name)
      } else {
        state.favorites.splice(index, 1)
      }
    },
    setSearchTerm: (state, action) => {
      state.searchTerm = action.payload
    },
    clearFavorites: (state) => {
      state.favorites = []
    },
  },
})

export const { toggleFavorite, setSearchTerm, clearFavorites } =
  pokemonSlice.actions

// Selectors
export const selectFavorites = (state) => state.pokemon.favorites
export const selectSearchTerm = (state) => state.pokemon.searchTerm
export const selectIsFavorite = (name) => (state) =>
  state.pokemon.favorites.includes(name)
