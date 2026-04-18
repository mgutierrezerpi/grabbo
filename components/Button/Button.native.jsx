import { Button as HeroButton } from 'heroui-native'

// Shared <Button> — native variant.
// Mirrors the prop surface of Button.web.jsx so callers never branch on
// platform — Metro picks this file on RN, Vite picks the .web.jsx on the web.
export default function Button({ children, variant = 'primary', color, ...rest }) {
  return (
    <HeroButton variant={variant} {...rest}>
      <HeroButton.LabelContent>{children}</HeroButton.LabelContent>
    </HeroButton>
  )
}
