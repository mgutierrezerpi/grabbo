import { beforeEach, afterEach, describe, expect, test, vi } from 'vitest'
import { configureStore } from '@reduxjs/toolkit'

import { authApi } from '@/services/auth'
import {
  authSlice,
  logout,
  selectCurrentUser,
  selectToken,
} from '@/store/slices/authSlice'

function makeStore() {
  return configureStore({
    reducer: {
      auth: authSlice.reducer,
      [authApi.reducerPath]: authApi.reducer,
    },
    middleware: (getDefault) => getDefault().concat(authApi.middleware),
  })
}

function jsonResponse(body, { status = 200, headers = {} } = {}) {
  return new Response(JSON.stringify(body), {
    status,
    headers: { 'Content-Type': 'application/json', ...headers },
  })
}

describe('authApi', () => {
  beforeEach(() => {
    localStorage.clear()
    vi.spyOn(globalThis, 'fetch')
  })
  afterEach(() => {
    localStorage.clear()
    vi.restoreAllMocks()
  })

  test('exposes the expected hooks and endpoints', () => {
    expect(authApi.reducerPath).toBe('authApi')
    expect(typeof authApi.endpoints.login.initiate).toBe('function')
    expect(typeof authApi.endpoints.signup.initiate).toBe('function')
    expect(typeof authApi.endpoints.logout.initiate).toBe('function')
    expect(typeof authApi.endpoints.me.initiate).toBe('function')
  })

  test('login captures the Authorization header into redux + localStorage', async () => {
    globalThis.fetch.mockResolvedValueOnce(
      jsonResponse(
        {
          data: {
            id: '1',
            type: 'user',
            attributes: { email: 'u@example.com', name: 'U' },
          },
        },
        { headers: { Authorization: 'Bearer jwt.abc' } },
      ),
    )

    const store = makeStore()
    await store.dispatch(
      authApi.endpoints.login.initiate({
        email: 'u@example.com',
        password: 'password123',
      }),
    )

    expect(selectToken(store.getState())).toBe('jwt.abc')
    expect(selectCurrentUser(store.getState())).toEqual({
      id: '1',
      email: 'u@example.com',
      name: 'U',
    })
    expect(localStorage.getItem('grabbo.token')).toBe('jwt.abc')
  })

  test('signup dispatches POST /users and captures the token', async () => {
    globalThis.fetch.mockResolvedValueOnce(
      jsonResponse(
        { data: { id: '2', type: 'user', attributes: { email: 'n@x.io' } } },
        { status: 201, headers: { Authorization: 'Bearer jwt.new' } },
      ),
    )

    const store = makeStore()
    await store.dispatch(
      authApi.endpoints.signup.initiate({
        email: 'n@x.io',
        password: 'password123',
      }),
    )

    const request = globalThis.fetch.mock.calls[0][0]
    expect(request.url).toMatch(/\/users$/)
    expect(request.method).toBe('POST')
    expect(selectToken(store.getState())).toBe('jwt.new')
  })

  test('responses without Authorization header leave state alone', async () => {
    globalThis.fetch.mockResolvedValueOnce(
      jsonResponse({ errors: [{ title: 'Invalid credentials' }] }, { status: 401 }),
    )

    const store = makeStore()
    await store.dispatch(
      authApi.endpoints.login.initiate({
        email: 'u@example.com',
        password: 'bad',
      }),
    )

    expect(selectToken(store.getState())).toBeNull()
  })

  test('prepareHeaders attaches the stored token on subsequent calls', async () => {
    const store = makeStore()
    store.dispatch(
      authSlice.actions.setCredentials({ token: 'stored.jwt', user: null }),
    )

    globalThis.fetch.mockResolvedValueOnce(
      jsonResponse({
        data: {
          id: '1',
          type: 'user',
          attributes: { email: 'u@example.com' },
        },
      }),
    )

    await store.dispatch(authApi.endpoints.me.initiate())
    const request = globalThis.fetch.mock.calls[0][0]
    expect(request.headers.get('authorization')).toBe('Bearer stored.jwt')
  })

  test('me transforms the JSON:API payload into a flat user', async () => {
    globalThis.fetch.mockResolvedValueOnce(
      jsonResponse({
        data: {
          id: '9',
          type: 'user',
          attributes: { email: 'me@x.io', name: 'Me' },
        },
      }),
    )

    const store = makeStore()
    const result = await store.dispatch(authApi.endpoints.me.initiate())
    expect(result.data).toEqual({ id: '9', email: 'me@x.io', name: 'Me' })
  })

  test('logout clears redux auth state after the request resolves', async () => {
    const store = makeStore()
    store.dispatch(
      authSlice.actions.setCredentials({ token: 't', user: { id: '1' } }),
    )
    globalThis.fetch.mockResolvedValueOnce(
      new Response(null, { status: 204 }),
    )

    await store.dispatch(authApi.endpoints.logout.initiate())
    expect(selectToken(store.getState())).toBeNull()
    expect(selectCurrentUser(store.getState())).toBeNull()
  })

  test('logout clears auth state even if the request rejects', async () => {
    const store = makeStore()
    store.dispatch(
      authSlice.actions.setCredentials({ token: 't', user: { id: '1' } }),
    )
    globalThis.fetch.mockResolvedValueOnce(
      jsonResponse({ errors: [] }, { status: 500 }),
    )

    await store.dispatch(authApi.endpoints.logout.initiate())
    expect(selectToken(store.getState())).toBeNull()
  })

  test('network errors leave credentials untouched', async () => {
    globalThis.fetch.mockRejectedValueOnce(new TypeError('network down'))

    const store = makeStore()
    store.dispatch(
      authSlice.actions.setCredentials({ token: 'prev', user: { id: '1' } }),
    )
    await store.dispatch(
      authApi.endpoints.login.initiate({ email: 'a@b.c', password: 'x' }),
    )
    // FETCH_ERROR case: result.meta?.response is undefined so setCredentials
    // is not re-dispatched.
    expect(selectToken(store.getState())).toBe('prev')
  })

  test('token-only responses (no JSON:API body) still persist the token', async () => {
    globalThis.fetch.mockResolvedValueOnce(
      new Response(null, {
        status: 204,
        headers: {
          Authorization: 'Bearer bare.jwt',
          'Content-Type': 'application/json',
        },
      }),
    )

    const store = makeStore()
    await store.dispatch(
      authApi.endpoints.login.initiate({ email: 'a@b.c', password: 'x' }),
    )
    expect(selectToken(store.getState())).toBe('bare.jwt')
    expect(selectCurrentUser(store.getState())).toBeNull()
  })

  test('logout action alone also clears the slice (reducer direct test)', () => {
    const store = makeStore()
    store.dispatch(
      authSlice.actions.setCredentials({ token: 't', user: { id: '1' } }),
    )
    store.dispatch(logout())
    expect(selectToken(store.getState())).toBeNull()
  })
})
