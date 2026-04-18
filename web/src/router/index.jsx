import { BrowserRouter, Routes, Route } from 'react-router'

import App from '@/App.jsx'
import { Home, About, Login } from '@/pages'
import { ROUTES } from '@/router/routes'
import ProtectedRoute from '@/router/ProtectedRoute'

export default function Router() {
  return (
    <BrowserRouter>
      <Routes>
        <Route element={<App />}>
          <Route path={ROUTES.LOGIN} element={<Login />} />
          <Route element={<ProtectedRoute />}>
            <Route index element={<Home />} />
            <Route path={ROUTES.ABOUT} element={<About />} />
          </Route>
        </Route>
      </Routes>
    </BrowserRouter>
  )
}
