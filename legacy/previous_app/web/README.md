# React Template

An opinionated React template with a pre-configured stack for building modern web applications.

## Tech Stack

| Category | Library |
|---|---|
| Framework | [React 19](https://react.dev/) |
| Build Tool | [Vite](https://vite.dev/) (SWC) |
| Routing | [React Router 7](https://reactrouter.com/) |
| State Management | [Redux Toolkit](https://redux-toolkit.js.org/) + [RTK Query](https://redux-toolkit.js.org/rtk-query/overview) |
| Forms | [React Hook Form](https://react-hook-form.com/) + [Zod](https://zod.dev/) |
| Styling | [Tailwind CSS 4](https://tailwindcss.com/) |
| Internationalization | [i18next](https://www.i18next.com/) |
| Testing | [Vitest](https://vitest.dev/) + [Testing Library](https://testing-library.com/) |
| Linting | [ESLint](https://eslint.org/) + [Prettier](https://prettier.io/) |

## Getting Started

```bash
npm install
cp .env.example .env
npm run dev
```

## Available Commands

| Command | Description |
|---|---|
| `npm run dev` | Start development server with HMR |
| `npm run build` | Build for production |
| `npm run preview` | Preview the production build locally |
| `npm run test` | Run tests once |
| `npm run test:watch` | Run tests in watch mode |
| `npm run lint` | Lint the codebase with ESLint |
| `npm run format` | Format code with Prettier |
| `bin/dev` | Start development server |
| `bin/check` | Run build, lint, and tests with coverage |

## Project Structure

```
├── bin/               # Shell scripts (dev, check)
├── public/            # Static files served as-is (favicon, robots.txt, manifest.json)
├── src/
│   ├── assets/        # Images, SVGs, and fonts imported in components (processed by Vite)
│   ├── components/    # Reusable UI components
│   ├── hooks/         # Custom React hooks
│   ├── i18n/          # Internationalization config and locale files
│   ├── pages/         # Route-level page components
│   ├── router/        # Route definitions
│   ├── services/      # API services (RTK Query)
│   ├── store/         # Redux store and slices
│   └── utils/         # Helper functions and constants
└── test/              # Tests mirroring the src/ folder structure
```

## Static Assets

The project has two folders for static files with different purposes:

- **`public/`** — Files that are served as-is, without any processing from Vite. They keep their original filename and are copied directly to the build output root. Use this for files that need a stable, predictable URL: favicons, `robots.txt`, `manifest.json`, Open Graph images, etc. Reference them with absolute paths (e.g., `/vite.svg`).

- **`src/assets/`** — Files that are imported in components and processed by Vite as part of the build. Vite appends a content hash to their filenames for cache-busting and can inline small files as base64. Use this for images, SVGs, and fonts that are referenced in code (e.g., `import logo from '@/assets/react.svg'`).

## Tests

Tests live in a top-level `test/` folder with a directory structure that mirrors `src/`:

```
test/
├── setup.js
├── components/
│   ├── PokemonCard/
│   │   └── PokemonCard.test.jsx
│   └── PokemonSearch/
│       └── PokemonSearch.test.jsx
├── hooks/
│   └── useFavorite.test.jsx
├── pages/
│   └── About/
│       └── About.test.jsx
├── services/
│   └── pokemon.test.js
└── store/
    └── slices/
        └── pokemonSlice.test.js
```

Coverage thresholds are enforced at 80% for `components`, `services`, `hooks`, and `store`. Run tests with coverage using `npm test -- --coverage` or `bin/check`.

## Path Aliases

The template includes pre-configured path aliases for cleaner imports:

```js
import Component from '@/components/Component'
import { store } from '@/store'
import { useFavorite } from '@/hooks/useFavorite'
```
