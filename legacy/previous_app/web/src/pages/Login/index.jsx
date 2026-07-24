import { useState } from 'react'
import { Controller, useForm } from 'react-hook-form'
import { useTranslation } from 'react-i18next'
import { useNavigate, Navigate } from 'react-router'
import { zodResolver } from '@hookform/resolvers/zod'
import { useSelector } from 'react-redux'
import { z } from 'zod'
import { Card, Form } from '@heroui/react'

import { Button, TextField } from 'components'
import { useRequestCodeMutation, useVerifyCodeMutation } from '@/services'
import { selectIsAuthenticated } from '@/store/slices'
import { ROUTES } from '@/router/routes'

const emailSchema = z.object({
  email: z.string().email(),
})

const codeSchema = z.object({
  code: z.string().regex(/^\d{6}$/, '6 digits'),
})

export default function Login() {
  const { t } = useTranslation()
  const navigate = useNavigate()
  const isAuthenticated = useSelector(selectIsAuthenticated)
  const [step, setStep] = useState('email')
  const [email, setEmail] = useState('')
  const [requestCode, { isLoading: isRequesting, error: requestError }] =
    useRequestCodeMutation()
  const [verifyCode, { isLoading: isVerifying, error: verifyError }] =
    useVerifyCodeMutation()

  const emailForm = useForm({
    resolver: zodResolver(emailSchema),
    defaultValues: { email: '' },
  })
  const codeForm = useForm({
    resolver: zodResolver(codeSchema),
    defaultValues: { code: '' },
  })

  if (isAuthenticated) {
    return <Navigate to={ROUTES.HOME} replace />
  }

  const onRequestCode = async ({ email: submitted }) => {
    try {
      await requestCode({ email: submitted }).unwrap()
      setEmail(submitted)
      setStep('code')
    } catch {
      // mutation state below surfaces the error
    }
  }

  const onVerifyCode = async ({ code }) => {
    try {
      await verifyCode({ email, code }).unwrap()
      navigate(ROUTES.HOME)
    } catch {
      // mutation state below surfaces the error
    }
  }

  const apiError =
    requestError?.data?.errors?.[0]?.detail ??
    verifyError?.data?.errors?.[0]?.detail

  return (
    <Card className="w-full max-w-sm mx-auto">
      <Card.Header>
        <Card.Title>{t('auth.signIn')}</Card.Title>
        <Card.Description>{t('auth.signInSubtitle')}</Card.Description>
      </Card.Header>

      <Card.Content>
        {step === 'email' ? (
          <Form
            onSubmit={emailForm.handleSubmit(onRequestCode)}
            className="flex flex-col gap-4"
          >
            <Controller
              name="email"
              control={emailForm.control}
              render={({ field }) => (
                <TextField
                  label={t('auth.email')}
                  type="email"
                  autoComplete="email"
                  value={field.value}
                  onChange={field.onChange}
                  onBlur={field.onBlur}
                  error={emailForm.formState.errors.email?.message}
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
              isPending={isRequesting}
              isDisabled={isRequesting}
              fullWidth
            >
              {isRequesting ? t('auth.sendingCode') : t('auth.requestCode')}
            </Button>
          </Form>
        ) : (
          <Form
            onSubmit={codeForm.handleSubmit(onVerifyCode)}
            className="flex flex-col gap-4"
          >
            <p className="text-sm text-gray-300">
              {t('auth.codeSent', { email })}
            </p>

            <Controller
              name="code"
              control={codeForm.control}
              render={({ field }) => (
                <TextField
                  label={t('auth.code')}
                  type="text"
                  inputMode="numeric"
                  autoComplete="one-time-code"
                  maxLength={6}
                  value={field.value}
                  onChange={field.onChange}
                  onBlur={field.onBlur}
                  error={codeForm.formState.errors.code?.message}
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
              isPending={isVerifying}
              isDisabled={isVerifying}
              fullWidth
            >
              {isVerifying ? t('auth.verifyingCode') : t('auth.verifyCode')}
            </Button>

            <button
              type="button"
              className="text-sm text-gray-400 hover:text-gray-200"
              onClick={() => {
                setStep('email')
                codeForm.reset()
              }}
            >
              {t('auth.useDifferentEmail')}
            </button>
          </Form>
        )}
      </Card.Content>
    </Card>
  )
}
