import { useTranslation } from 'react-i18next'

import { useGetPokemonByNameQuery } from '@/services'
import { useFavorite } from '@/hooks/useFavorite'

export default function PokemonCard({ name }) {
  const { data, error, isLoading } = useGetPokemonByNameQuery(name)
  const { isFavorite, toggle } = useFavorite(name)
  const { t } = useTranslation()

  if (error) return <p>Error loading {name}</p>
  if (isLoading) return <p>Loading...</p>
  if (!data) return null

  return (
    <div className="flex flex-col items-center rounded-lg border border-gray-700 p-4">
      <h3 className="text-lg font-semibold capitalize">{data.species.name}</h3>
      <img src={data.sprites.front_shiny} alt={data.species.name} />
      <button
        className="mt-2 rounded-lg border border-transparent bg-surface-raised px-5 py-2.5 text-sm font-medium cursor-pointer transition-colors hover:border-accent"
        onClick={toggle}
      >
        {isFavorite ? t('home.removeFavorite') : t('home.addFavorite')}
      </button>
    </div>
  )
}
