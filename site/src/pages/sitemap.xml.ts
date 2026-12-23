import type { APIRoute } from 'astro';
import { absolute, routes } from '../lib/discovery';

export const GET: APIRoute = ({ site }) => {
  const origin = site ?? new URL('https://dev.byebyebryan.com/');
  const urls = routes.map(path => site ? absolute(path, origin) : new URL('/cubey' + path, origin));
  return new Response([
    '<?xml version="1.0" encoding="UTF-8"?>',
    '<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">',
    ...urls.map(url => '  <url><loc>' + url.href + '</loc></url>'),
    '</urlset>',
    '',
  ].join('\n'), { headers: { 'Content-Type': 'application/xml; charset=utf-8' } });
};
