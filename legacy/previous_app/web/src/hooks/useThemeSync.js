import { useEffect } from 'react'
import { useSelector } from 'react-redux'

import { selectTheme } from '@/store/slices'

// Mirrors the redux `theme.mode` onto <html>'s data-theme + .dark class so
// HeroUI's `:is(.dark, [data-theme="dark"])` selectors (see
// @heroui/styles/dist/variants/index.css) flip between palettes.
export default function useThemeSync() {
  const mode = useSelector(selectTheme)
  useEffect(() => {
    const root = document.documentElement
    root.dataset.theme = mode
    root.classList.toggle('dark', mode === 'dark')
  }, [mode])
}
