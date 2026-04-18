import { Navigate, Outlet } from 'react-router'
import { useSelector } from 'react-redux'

import { selectIsAuthenticated } from '@/store/slices'
import { ROUTES } from '@/router/routes'

export default function ProtectedRoute() {
  const isAuthenticated = useSelector(selectIsAuthenticated)
  if (!isAuthenticated) {
    return <Navigate to={ROUTES.LOGIN} replace />
  }
  return <Outlet />
}
