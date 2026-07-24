import { useDispatch, useSelector } from 'react-redux'
import { Button } from '@heroui/react'

// Shared theme toggle — web variant.
// Reads/writes the redux `theme.mode` slice; useThemeSync (in the web app)
// mirrors that onto <html> so HeroUI's dark-mode variants activate.
export default function ThemeToggle({ selectTheme, toggleTheme }) {
  const mode = useSelector(selectTheme)
  const dispatch = useDispatch()
  const next = mode === 'dark' ? 'light' : 'dark'
  return (
    <Button
      size="sm"
      variant="ghost"
      aria-label={`Switch to ${next} theme`}
      onPress={() => dispatch(toggleTheme())}
    >
      {mode === 'dark' ? '☀' : '☾'}
    </Button>
  )
}
