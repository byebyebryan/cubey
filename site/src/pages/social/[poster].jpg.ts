import type { APIRoute } from 'astro';
import { resolve } from 'node:path';
import sharp from 'sharp';
import { asset } from '../../data/catalog';
import { discover, routes } from '../../lib/discovery';

export function getStaticPaths() {
  const posters = new Set(routes.map(path => discover(path).image!.id));
  return [...posters].map(poster => ({ params: { poster } }));
}

export const GET: APIRoute = async ({ params }) => {
  const image = asset(params.poster!);
  const bytes = await sharp(resolve('public', '.' + image.file)).jpeg({quality:91}).toBuffer();
  return new Response(new Uint8Array(bytes), { headers: { 'Content-Type':'image/jpeg' } });
};
