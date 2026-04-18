import { createSlice } from '@reduxjs/toolkit'

const TOKEN_KEY = 'grabbo.token'

const initialState = {
  token: localStorage.getItem(TOKEN_KEY) || null,
  user: null,
}

export const authSlice = createSlice({
  name: 'auth',
  initialState,
  reducers: {
    setCredentials: (state, action) => {
      const { token, user } = action.payload
      state.token = token
      state.user = user
      if (token) {
        localStorage.setItem(TOKEN_KEY, token)
      }
    },
    setUser: (state, action) => {
      state.user = action.payload
    },
    logout: (state) => {
      state.token = null
      state.user = null
      localStorage.removeItem(TOKEN_KEY)
    },
  },
})

export const { setCredentials, setUser, logout } = authSlice.actions

export const selectToken = (state) => state.auth.token
export const selectCurrentUser = (state) => state.auth.user
export const selectIsAuthenticated = (state) => Boolean(state.auth.token)
