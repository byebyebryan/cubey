import { defineConfig } from 'astro/config';

export default defineConfig({
  output: 'static',
  trailingSlash: 'always',
  site: process.env.SITE_ORIGIN,
  base: process.env.SITE_BASE || '/',
  // Keep scoped styles portable when the same build is mounted under a
  // different prefix. Shared public styles already use page-relative URLs.
  build: { format: 'directory', inlineStylesheets: 'always' },
});
