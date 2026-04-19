import { createApi, fetchBaseQuery } from '@reduxjs/toolkit/query/react'

import { selectToken, setCredentials, logout } from '@/store/slices/authSlice'

// Rails devise-jwt returns the minted JWT in the `Authorization: Bearer …`
// response header on login; clients must echo it back on subsequent
// requests. This base query attaches the stored token to every call.
const baseQuery = fetchBaseQuery({
  baseUrl: import.meta.env.VITE_API_URL,
  prepareHeaders: (headers, { getState }) => {
    const token = selectToken(getState())
    if (token) {
      headers.set('Authorization', `Bearer ${token}`)
    }
    return headers
  },
})

// Wraps the base query so we can pull the freshly minted JWT out of the
// Authorization response header for dispatches that mint one (verifyCode).
const baseQueryWithToken = async (args, api, extraOptions) => {
  const result = await baseQuery(args, api, extraOptions)
  if (result.meta?.response) {
    const header = result.meta.response.headers.get('authorization')
    if (header) {
      const token = header.replace(/^Bearer\s+/i, '')
      const user = result.data?.data
        ? { id: result.data.data.id, ...result.data.data.attributes }
        : null
      api.dispatch(setCredentials({ token, user }))
    }
  }
  return result
}

export const authApi = createApi({
  reducerPath: 'authApi',
  baseQuery: baseQueryWithToken,
  endpoints: (builder) => ({
    requestCode: builder.mutation({
      query: ({ email, name }) => ({
        url: 'login_codes',
        method: 'POST',
        body: { user: { email, name } },
      }),
    }),
    verifyCode: builder.mutation({
      query: ({ email, code }) => ({
        url: 'sessions',
        method: 'POST',
        body: { user: { email, code } },
      }),
    }),
    logout: builder.mutation({
      query: () => ({ url: 'sessions', method: 'DELETE' }),
      async onQueryStarted(_arg, { dispatch, queryFulfilled }) {
        try {
          await queryFulfilled
        } catch {
          // We still want to drop local credentials when the server rejects —
          // a stale/revoked JWT should land the user back at /auth either way.
        }
        dispatch(logout())
      },
    }),
    me: builder.query({
      query: () => 'me',
      transformResponse: (response) => ({
        id: response.data.id,
        ...response.data.attributes,
      }),
    }),
  }),
})

export const {
  useRequestCodeMutation,
  useVerifyCodeMutation,
  useLogoutMutation,
  useMeQuery,
} = authApi
