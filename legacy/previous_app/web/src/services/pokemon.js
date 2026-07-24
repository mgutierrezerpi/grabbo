import { createApi, fetchBaseQuery } from '@reduxjs/toolkit/query/react'

// Pokemon API is public / unrelated to our Rails backend — hit pokeapi.co
// directly instead of routing through VITE_API_URL.
export const pokemonApi = createApi({
  reducerPath: 'pokemonApi',
  baseQuery: fetchBaseQuery({
    baseUrl:
      import.meta.env.VITE_POKEMON_API_URL || 'https://pokeapi.co/api/v2/',
  }),
  endpoints: (builder) => ({
    getPokemonByName: builder.query({
      query: (name) => `pokemon/${name}`,
    }),
  }),
})

export const { useGetPokemonByNameQuery } = pokemonApi
