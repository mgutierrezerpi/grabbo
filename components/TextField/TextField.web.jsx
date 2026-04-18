import { forwardRef } from 'react'
import { TextField as HeroTextField, Label, Input, FieldError } from '@heroui/react'

// Shared <TextField> — web variant.
// Accepts a pass-through `inputRef` so react-hook-form can wire its register()
// ref onto the underlying <input>.
const TextField = forwardRef(function TextField(
  { label, type = 'text', autoComplete, placeholder, error, inputProps, inputRef, ...rest },
  ref,
) {
  const isInvalid = Boolean(error)
  return (
    <HeroTextField isInvalid={isInvalid} ref={ref} {...rest}>
      {label && <Label>{label}</Label>}
      <Input
        type={type}
        autoComplete={autoComplete}
        placeholder={placeholder}
        ref={inputRef}
        {...inputProps}
      />
      {isInvalid && <FieldError>{error}</FieldError>}
    </HeroTextField>
  )
})

export default TextField
