import { useTranslation } from 'react-i18next'
import { Button } from 'heroui-native'

// Shared language toggle — native variant. Mirrors the web API so
// `import { LanguageToggle } from 'components'` works in both apps.
export default function LanguageToggle({ languages = ['es', 'en'] }) {
  const { i18n } = useTranslation()
  const current = i18n.resolvedLanguage || i18n.language || languages[0]
  const idx = languages.indexOf(current)
  const next = languages[(idx + 1) % languages.length] || languages[0]
  return (
    <Button onPress={() => i18n.changeLanguage(next)}>
      <Button.LabelContent>{current.toUpperCase()}</Button.LabelContent>
    </Button>
  )
}
