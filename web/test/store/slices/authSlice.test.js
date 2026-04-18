import { afterEach, beforeEach, describe, expect, test, vi } from 'vitest'

describe('authSlice', () => {
  beforeEach(() => {
    localStorage.clear()
    vi.resetModules()
  })
  afterEach(() => {
    localStorage.clear()
    vi.resetModules()
  })

  test('initial state is empty when no token is persisted', async () => {
    const { authSlice } = await import('@/store/slices/authSlice')
    const state = authSlice.reducer(undefined, { type: 'unknown' })
    expect(state).toEqual({ token: null, user: null })
  })

  test('initial state hydrates token from localStorage', async () => {
    localStorage.setItem('grabbo.token', 'persisted-token')
    const { authSlice } = await import('@/store/slices/authSlice')
    const state = authSlice.reducer(undefined, { type: 'unknown' })
    expect(state.token).toBe('persisted-token')
  })

  test('setCredentials stores token + user and persists token', async () => {
    const { authSlice, setCredentials } = await import(
      '@/store/slices/authSlice'
    )
    const state = authSlice.reducer(
      undefined,
      setCredentials({ token: 't', user: { id: '1', email: 'a@b.c' } }),
    )
    expect(state.token).toBe('t')
    expect(state.user).toEqual({ id: '1', email: 'a@b.c' })
    expect(localStorage.getItem('grabbo.token')).toBe('t')
  })

  test('setCredentials without a token does not touch localStorage', async () => {
    const { authSlice, setCredentials } = await import(
      '@/store/slices/authSlice'
    )
    const state = authSlice.reducer(
      undefined,
      setCredentials({ token: null, user: { id: '1' } }),
    )
    expect(state.token).toBeNull()
    expect(localStorage.getItem('grabbo.token')).toBeNull()
  })

  test('setUser updates the user without touching the token', async () => {
    const { authSlice, setCredentials, setUser } = await import(
      '@/store/slices/authSlice'
    )
    let state = authSlice.reducer(
      undefined,
      setCredentials({ token: 't', user: { id: '1' } }),
    )
    state = authSlice.reducer(state, setUser({ id: '1', email: 'x@y.z' }))
    expect(state.user).toEqual({ id: '1', email: 'x@y.z' })
    expect(state.token).toBe('t')
  })

  test('logout clears state and localStorage', async () => {
    const { authSlice, setCredentials, logout } = await import(
      '@/store/slices/authSlice'
    )
    let state = authSlice.reducer(
      undefined,
      setCredentials({ token: 't', user: { id: '1' } }),
    )
    state = authSlice.reducer(state, logout())
    expect(state).toEqual({ token: null, user: null })
    expect(localStorage.getItem('grabbo.token')).toBeNull()
  })

  test('selectors return token / user / isAuthenticated', async () => {
    const { selectToken, selectCurrentUser, selectIsAuthenticated } =
      await import('@/store/slices/authSlice')
    const state = { auth: { token: 't', user: { id: '1' } } }
    expect(selectToken(state)).toBe('t')
    expect(selectCurrentUser(state)).toEqual({ id: '1' })
    expect(selectIsAuthenticated(state)).toBe(true)
    expect(selectIsAuthenticated({ auth: { token: null, user: null } })).toBe(
      false,
    )
  })
})
