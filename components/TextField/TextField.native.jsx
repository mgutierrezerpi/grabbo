import { Input, Label } from 'heroui-native'
import { View, Text } from 'react-native'

// Shared <TextField> — native variant.
// Prop surface mirrors TextField.web.jsx so callers never branch on platform.
export default function TextField({
  label,
  type = 'text',
  placeholder,
  error,
  value,
  onChange,
  onBlur,
  ...rest
}) {
  const keyboardType = type === 'email' ? 'email-address' : 'default'
  return (
    <View>
      {label && <Label>{label}</Label>}
      <Input
        value={value}
        onChangeText={onChange}
        onBlur={onBlur}
        placeholder={placeholder}
        keyboardType={keyboardType}
        secureTextEntry={type === 'password'}
        {...rest}
      />
      {error && <Text style={{ color: '#ef4444', fontSize: 12 }}>{error}</Text>}
    </View>
  )
}
