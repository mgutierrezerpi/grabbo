import { useTranslation } from 'react-i18next'
import { Button } from '@heroui/react'

// Shared language toggle — web variant.
// Single button that displays the current language code and cycles through
// the provided `languages` list on press. Collapses the old EN/ES pair into
// one chip so the header stays compact on narrow viewports.
export default function LanguageToggle({ languages = ['es', 'en'] }) {
  const { i18n } = useTranslation()
  const current = i18n.resolvedLanguage || i18n.language || languages[0]
  const idx = languages.indexOf(current)
  const next = languages[(idx + 1) % languages.length] || languages[0]
  return (
    <Button
      size="sm"
      variant="ghost"
      aria-label={`Switch language to ${next.toUpperCase()}`}
      onPress={() => i18n.changeLanguage(next)}
    >
      {current.toUpperCase()}
    </Button>
  )
}
