import { Controller, useForm } from 'react-hook-form'
import { useTranslation } from 'react-i18next'
import { useNavigate, Navigate } from 'react-router'
import { zodResolver } from '@hookform/resolvers/zod'
import { useSelector } from 'react-redux'
import { z } from 'zod'
import { Card, Form } from '@heroui/react'

import { Button, TextField } from 'components'
import { useLoginMutation } from '@/services'
import { selectIsAuthenticated } from '@/store/slices'
import { ROUTES } from '@/router/routes'

const schema = z.object({
  email: z.string().email(),
  password: z.string().min(1),
})

export default function Login() {
  const { t } = useTranslation()
  const navigate = useNavigate()
  const isAuthenticated = useSelector(selectIsAuthenticated)
  const [login, { isLoading, error }] = useLoginMutation()

  const {
    control,
    handleSubmit,
    formState: { errors },
  } = useForm({
    resolver: zodResolver(schema),
    defaultValues: { email: '', password: '' },
  })

  if (isAuthenticated) {
    return <Navigate to={ROUTES.HOME} replace />
  }

  const onSubmit = async (data) => {
    try {
      await login(data).unwrap()
      navigate(ROUTES.HOME)
    } catch {
      // mutation state below surfaces the error
    }
  }

  const apiError = error?.data?.errors?.[0]?.detail

  return (
    <Card className="w-full max-w-sm mx-auto">
      <Card.Header>
        <Card.Title>{t('auth.signIn')}</Card.Title>
        <Card.Description>
          {t('auth.signInSubtitle', 'Enter your credentials to continue')}
        </Card.Description>
      </Card.Header>

      <Card.Content>
        <Form onSubmit={handleSubmit(onSubmit)} className="flex flex-col gap-4">
          <Controller
            name="email"
            control={control}
            render={({ field }) => (
              <TextField
                label={t('auth.email')}
                type="email"
                autoComplete="email"
                value={field.value}
                onChange={field.onChange}
                onBlur={field.onBlur}
                error={errors.email?.message}
              />
            )}
          />

          <Controller
            name="password"
            control={control}
            render={({ field }) => (
              <TextField
                label={t('auth.password')}
                type="password"
                autoComplete="current-password"
                value={field.value}
                onChange={field.onChange}
                onBlur={field.onBlur}
                error={errors.password?.message}
              />
            )}
          />

          {apiError && (
            <p role="alert" className="text-sm text-red-400">
              {apiError}
            </p>
          )}

          <Button
            type="submit"
            isPending={isLoading}
            isDisabled={isLoading}
            fullWidth
          >
            {isLoading ? t('auth.signingIn') : t('auth.signIn')}
          </Button>
        </Form>
      </Card.Content>
    </Card>
  )
}
