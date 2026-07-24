import '@testing-library/jest-dom'
import i18n from '@/i18n'

// Pin tests to English so snapshot assertions remain stable regardless of
// the app's default (user-facing default is now Spanish).
i18n.changeLanguage('en')

// Force an absolute API base URL in tests so RTK Query's fetchBaseQuery can
// construct valid Request objects under jsdom (which lacks a document origin).
import.meta.env.VITE_API_URL = 'http://localhost:3000/api/v1/'
