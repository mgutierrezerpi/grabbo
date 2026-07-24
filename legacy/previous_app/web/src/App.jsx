import { useEffect } from 'react'
import { Link, Outlet } from 'react-router'
import { useTranslation } from 'react-i18next'
import { useDispatch, useSelector } from 'react-redux'

import { Button, LanguageToggle, ThemeToggle } from 'components'
import { useLogoutMutation, useMeQuery } from '@/services'
import { ROUTES } from '@/router/routes'
import {
  selectCurrentUser,
  selectIsAuthenticated,
  selectTheme,
  setUser,
  toggleTheme,
} from '@/store/slices'
import useThemeSync from '@/hooks/useThemeSync'

export default function App() {
  useThemeSync()
  const { t } = useTranslation()
  const dispatch = useDispatch()
  const isAuthenticated = useSelector(selectIsAuthenticated)
  const currentUser = useSelector(selectCurrentUser)
  const [logout] = useLogoutMutation()

  // Hydrate the persisted user whenever we have a token but no user (e.g.
  // after a page reload, where the token comes back from localStorage but
  // redux state is reset).
  const { data: me } = useMeQuery(undefined, {
    skip: !isAuthenticated || !!currentUser,
  })
  useEffect(() => {
    if (me) dispatch(setUser(me))
  }, [me, dispatch])

  return (
    <div className="min-h-screen flex flex-col items-center px-4 py-6 sm:px-8 sm:py-8 bg-background text-foreground">
      <header className="w-full max-w-5xl flex flex-wrap items-center justify-between gap-3 mb-6">
        <h1 className="text-2xl sm:text-3xl font-bold">{t('title')}</h1>
        <div className="flex flex-wrap items-center gap-2">
          {isAuthenticated && currentUser && (
            <>
              <span className="hidden sm:inline text-sm text-muted">
                {currentUser.email}
              </span>
              <Button size="sm" variant="ghost" onPress={() => logout()}>
                {t('auth.signOut')}
              </Button>
            </>
          )}
          <ThemeToggle selectTheme={selectTheme} toggleTheme={toggleTheme} />
          <LanguageToggle languages={['es', 'en']} />
        </div>
      </header>

      {isAuthenticated && (
        <nav className="flex gap-4 mb-6">
          <Link to={ROUTES.HOME} className="text-accent hover:underline">
            {t('nav.home')}
          </Link>
          <Link to={ROUTES.ABOUT} className="text-accent hover:underline">
            {t('nav.about')}
          </Link>
        </nav>
      )}

      <main className="w-full max-w-5xl flex flex-col items-center">
        <Outlet />
      </main>
    </div>
  )
}
