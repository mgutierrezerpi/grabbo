import { useSelector } from 'react-redux'
import { useTranslation } from 'react-i18next'

import { selectFavorites } from '@/store/slices'
import { PokemonCard, PokemonSearch } from '@/components'

export default function Home() {
  const favorites = useSelector(selectFavorites)
  const { t } = useTranslation()

  return (
    <>
      <div className="flex gap-6 mb-8">
        <PokemonCard name="bulbasaur" />
        <PokemonCard name="pikachu" />
      </div>
      <PokemonSearch />
      <h3 className="text-xl font-semibold mb-2 mt-8">
        {t('home.favorites')} ({favorites.length})
      </h3>
      {favorites.length === 0 ? (
        <p className="text-gray-400">{t('home.noFavorites')}</p>
      ) : (
        <ul className="list-disc list-inside">
          {favorites.map((name) => (
            <li key={name} className="capitalize">
              {name}
            </li>
          ))}
        </ul>
      )}
    </>
  )
}
