import { useTranslation } from 'react-i18next'

export default function About() {
  const { t } = useTranslation()

  return (
    <>
      <h2 className="text-2xl font-bold mb-4">{t('about.title')}</h2>
      <p className="text-gray-400">{t('about.description')}</p>
    </>
  )
}
