import { defineConfig } from 'vite';

export default defineConfig({
  base: '/',
  server: { host: '0.0.0.0', allowedHosts: true },
  preview: { host: '0.0.0.0', allowedHosts: true },
  build: {
    target: 'es2022',
    assetsInlineLimit: 4096,
    sourcemap: false,
    rollupOptions: { output: { manualChunks: { 'three-vendor': ['three'] } } },
  },
});
