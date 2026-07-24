import { createSlice } from '@reduxjs/toolkit'

const STORAGE_KEY = 'grabbo.theme'

// This module only runs in the web bundle (never SSR), so `window` is always
// defined at load time — no guards needed.
function readInitial() {
  const stored = window.localStorage.getItem(STORAGE_KEY)
  if (stored === 'light' || stored === 'dark') return stored
  const prefersDark = window.matchMedia?.('(prefers-color-scheme: dark)').matches
  return prefersDark ? 'dark' : 'light'
}

const initialState = { mode: readInitial() }

export const themeSlice = createSlice({
  name: 'theme',
  initialState,
  reducers: {
    setTheme: (state, action) => {
      state.mode = action.payload
      window.localStorage.setItem(STORAGE_KEY, action.payload)
    },
    toggleTheme: (state) => {
      state.mode = state.mode === 'dark' ? 'light' : 'dark'
      window.localStorage.setItem(STORAGE_KEY, state.mode)
    },
  },
})

export const { setTheme, toggleTheme } = themeSlice.actions

export const selectTheme = (state) => state.theme.mode
