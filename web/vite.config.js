import { defineConfig } from 'vite'
import react from '@vitejs/plugin-react-swc'
import { fileURLToPath, URL } from 'node:url'
import tailwindcss from '@tailwindcss/vite'

// https://vite.dev/config/
export default defineConfig({
  plugins: [react(), tailwindcss()],
  resolve: {
    // Resolve the shared components/ folder's platform extensions — any
    // bare `./Foo` import inside components/ resolves `Foo.web.jsx` first, so
    // the web bundle never pulls in the RN variant.
    extensions: [
      '.web.jsx',
      '.web.js',
      '.jsx',
      '.js',
      '.mjs',
      '.json',
    ],
    alias: {
      '@': fileURLToPath(new URL('./src', import.meta.url)),
      '@components': fileURLToPath(new URL('./src/components', import.meta.url)),
      '@pages': fileURLToPath(new URL('./src/pages', import.meta.url)),
      '@services': fileURLToPath(new URL('./src/services', import.meta.url)),
      '@store': fileURLToPath(new URL('./src/store', import.meta.url)),
      '@hooks': fileURLToPath(new URL('./src/hooks', import.meta.url)),
      '@utils': fileURLToPath(new URL('./src/utils', import.meta.url)),
      '@router': fileURLToPath(new URL('./src/router', import.meta.url)),
      '@styles': fileURLToPath(new URL('./src/styles', import.meta.url)),
    },
    // Shared cross-platform components live at the repo root but are linked
    // in as a regular `file:../components` dependency (see package.json), so
    // `import { Button } from 'components'` resolves through the symlink in
    // web/node_modules/components. Keeping preserveSymlinks: true means
    // Rollup walks up from web/node_modules/components/... → web/node_modules,
    // so packages like @heroui/react / react-i18next resolve here (one copy,
    // no duplicate React contexts).
    preserveSymlinks: true,
  },
  server: {
    fs: {
      // Shared components live outside web/ — allow Vite to serve them.
      allow: ['..'],
    },
  },
  // Asset URLs and history basename live under /app so the Rails landing at /
  // doesn't collide with the SPA shell. Matches router/index.jsx basename.
  base: '/app/',
  build: {
    outDir: '../api/public/app',
    emptyOutDir: true,
    chunkSizeWarningLimit: 600,
    rollupOptions: {
      output: {
        manualChunks: {
          react: ['react', 'react/jsx-runtime'],
          'react-dom': ['react-dom', 'react-dom/client'],
          'react-router': ['react-router'],
          redux: ['@reduxjs/toolkit', 'react-redux'],
          i18n: ['i18next', 'react-i18next'],
          forms: ['react-hook-form', '@hookform/resolvers', 'zod'],
        },
      },
    },
  },
})
