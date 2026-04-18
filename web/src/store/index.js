import { configureStore } from '@reduxjs/toolkit'
import { setupListeners } from '@reduxjs/toolkit/query'

import { authApi, pokemonApi } from '@/services'
import { authSlice, pokemonSlice, themeSlice } from '@/store/slices'

export const store = configureStore({
  reducer: {
    auth: authSlice.reducer,
    theme: themeSlice.reducer,
    pokemon: pokemonSlice.reducer,
    [authApi.reducerPath]: authApi.reducer,
    [pokemonApi.reducerPath]: pokemonApi.reducer,
  },
  middleware: (getDefaultMiddleware) =>
    getDefaultMiddleware().concat(authApi.middleware, pokemonApi.middleware),
})

setupListeners(store.dispatch)
