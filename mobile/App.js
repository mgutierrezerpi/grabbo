import 'react-native-gesture-handler'
import { StatusBar } from 'expo-status-bar'
import { StyleSheet, Text, View } from 'react-native'
import { HeroUINativeProvider } from 'heroui-native'

import { Button } from 'components'

export default function App() {
  return (
    <HeroUINativeProvider>
      <View style={styles.container}>
        <Text style={styles.title}>Grabbo mobile</Text>
        <Button onPress={() => {}}>Shared Button</Button>
        <StatusBar style="auto" />
      </View>
    </HeroUINativeProvider>
  )
}

const styles = StyleSheet.create({
  container: {
    flex: 1,
    backgroundColor: '#fff',
    alignItems: 'center',
    justifyContent: 'center',
    gap: 16,
  },
  title: {
    fontSize: 20,
    fontWeight: '600',
  },
})
