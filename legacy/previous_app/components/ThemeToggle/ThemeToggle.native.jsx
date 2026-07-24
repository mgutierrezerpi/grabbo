import { useDispatch, useSelector } from 'react-redux'
import { Button } from 'heroui-native'

// Shared theme toggle — native variant. Mirrors the web API so both platforms
// can `import { ThemeToggle } from 'components'` without branching.
export default function ThemeToggle({ selectTheme, toggleTheme }) {
  const mode = useSelector(selectTheme)
  const dispatch = useDispatch()
  return (
    <Button onPress={() => dispatch(toggleTheme())}>
      <Button.LabelContent>{mode === 'dark' ? '☀' : '☾'}</Button.LabelContent>
    </Button>
  )
}
