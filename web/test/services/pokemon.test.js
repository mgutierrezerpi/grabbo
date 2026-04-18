import { describe, expect, test } from 'vitest'

import { configureStore } from '@reduxjs/toolkit'

import { pokemonApi, useGetPokemonByNameQuery } from '@/services/pokemon'

describe('pokemonApi', () => {
  test('has the correct reducerPath', () => {
    expect(pokemonApi.reducerPath).toBe('pokemonApi')
  })

  test('has getPokemonByName endpoint defined', () => {
    expect(pokemonApi.endpoints.getPokemonByName).toBeDefined()
  })

  test('getPokemonByName endpoint has initiate function', () => {
    expect(typeof pokemonApi.endpoints.getPokemonByName.initiate).toBe(
      'function',
    )
  })

  test('exports useGetPokemonByNameQuery hook', () => {
    expect(typeof useGetPokemonByNameQuery).toBe('function')
  })

  test('has a reducer and middleware', () => {
    expect(typeof pokemonApi.reducer).toBe('function')
    expect(typeof pokemonApi.middleware).toBe('function')
  })

  test('getPokemonByName dispatches a query action with the correct endpoint', () => {
    const store = configureStore({
      reducer: { [pokemonApi.reducerPath]: pokemonApi.reducer },
      middleware: (getDefault) => getDefault().concat(pokemonApi.middleware),
    })

    store.dispatch(pokemonApi.endpoints.getPokemonByName.initiate('pikachu'))

    const state = store.getState()
    const cacheKeys = Object.keys(state.pokemonApi.queries)
    expect(cacheKeys.some((key) => key.includes('pikachu'))).toBe(true)
  })
})
