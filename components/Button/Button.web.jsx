import { Button as HeroButton } from '@heroui/react'

// Shared <Button> — web variant.
// Keep the prop surface aligned with Button.native.jsx so either platform can
// drop in without callers knowing which file the bundler picked.
export default function Button({ children, variant = 'solid', color = 'primary', ...rest }) {
  return (
    <HeroButton variant={variant} color={color} {...rest}>
      {children}
    </HeroButton>
  )
}
