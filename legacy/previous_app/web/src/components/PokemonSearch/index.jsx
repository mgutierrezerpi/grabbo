import { useState } from 'react'
import { useForm } from 'react-hook-form'
import { useTranslation } from 'react-i18next'
import { zodResolver } from '@hookform/resolvers/zod'
import { z } from 'zod'

import { useGetPokemonByNameQuery } from '@/services'

export default function PokemonSearch() {
  const { t } = useTranslation()

  // Example: Zod schema for form validation
  const searchSchema = z.object({
    name: z
      .string()
      .min(1, t('search.validation.required'))
      .max(20, t('search.validation.tooLong'))
      .regex(/^[a-zA-Z-]+$/, t('search.validation.invalidChars')),
  })
  const [searchName, setSearchName] = useState('')
  const {
    register,
    handleSubmit,
    formState: { errors },
  } = useForm({
    resolver: zodResolver(searchSchema),
  })

  // Example: React Hook Form + RTK Query
  const { data, error, isLoading } = useGetPokemonByNameQuery(searchName, {
    skip: !searchName,
  })

  const onSubmit = ({ name }) => {
    setSearchName(name.toLowerCase().trim())
  }

  return (
    <div className="flex flex-col items-center">
      <form onSubmit={handleSubmit(onSubmit)} className="flex gap-2">
        <input
          {...register('name')}
          placeholder={t('search.placeholder')}
          className="rounded border border-gray-600 bg-transparent px-3 py-1 text-sm"
        />
        <button
          type="submit"
          className="rounded-lg border border-transparent bg-surface-raised px-5 py-2.5 text-sm font-medium cursor-pointer transition-colors hover:border-accent"
        >
          {t('search.button')}
        </button>
      </form>
      {errors.name && (
        <p className="mt-1 text-sm text-red-400">{errors.name.message}</p>
      )}
      {isLoading && <p className="mt-4">Loading...</p>}
      {error && <p className="mt-4 text-red-400">{t('search.notFound')}</p>}
      {data && (
        <div className="mt-4 flex flex-col items-center">
          <h3 className="text-lg font-semibold capitalize">
            {data.species.name}
          </h3>
          <img src={data.sprites.front_shiny} alt={data.species.name} />
        </div>
      )}
    </div>
  )
}
