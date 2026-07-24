import { describe, expect, test } from 'vitest'

import {
  pokemonSlice,
  toggleFavorite,
  setSearchTerm,
  clearFavorites,
  selectFavorites,
  selectSearchTerm,
  selectIsFavorite,
} from '@/store/slices/pokemonSlice'

const reducer = pokemonSlice.reducer

describe('pokemonSlice', () => {
  test('has correct initial state', () => {
    const state = reducer(undefined, { type: 'unknown' })
    expect(state).toEqual({ favorites: [], searchTerm: '' })
  })

  test('toggleFavorite adds a pokemon', () => {
    const state = reducer(undefined, toggleFavorite('pikachu'))
    expect(state.favorites).toEqual(['pikachu'])
  })

  test('toggleFavorite removes a pokemon if already in favorites', () => {
    let state = reducer(undefined, toggleFavorite('pikachu'))
    state = reducer(state, toggleFavorite('pikachu'))
    expect(state.favorites).toEqual([])
  })

  test('setSearchTerm updates the search term', () => {
    const state = reducer(undefined, setSearchTerm('bulbasaur'))
    expect(state.searchTerm).toBe('bulbasaur')
  })

  test('clearFavorites empties the favorites list', () => {
    let state = reducer(undefined, toggleFavorite('pikachu'))
    state = reducer(state, toggleFavorite('charmander'))
    state = reducer(state, clearFavorites())
    expect(state.favorites).toEqual([])
  })
})

describe('selectors', () => {
  const mockState = {
    pokemon: { favorites: ['pikachu', 'bulbasaur'], searchTerm: 'char' },
  }

  test('selectFavorites returns favorites', () => {
    expect(selectFavorites(mockState)).toEqual(['pikachu', 'bulbasaur'])
  })

  test('selectSearchTerm returns search term', () => {
    expect(selectSearchTerm(mockState)).toBe('char')
  })

  test('selectIsFavorite returns true for a favorite', () => {
    expect(selectIsFavorite('pikachu')(mockState)).toBe(true)
  })

  test('selectIsFavorite returns false for a non-favorite', () => {
    expect(selectIsFavorite('charmander')(mockState)).toBe(false)
  })
})
