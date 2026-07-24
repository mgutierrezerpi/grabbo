import { render } from '@testing-library/react'
import { expect, test } from 'vitest'

import { About } from '@/pages'

test('About page matches snapshot', () => {
  const { container } = render(<About />)
  expect(container).toMatchSnapshot()
})
