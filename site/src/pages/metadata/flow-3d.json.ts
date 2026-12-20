import type { APIRoute } from 'astro';
import { source, samples } from '../../../media/receipts/gas-scenes.json';

export const GET: APIRoute = () => new Response(JSON.stringify({
  scene: 'Smoke 3D · Bowed Plumes',
  projectSha256: source.projectSha256,
  sampling: 'Zero-based xyz. Each pair is minus the lower sample and plus the current component.',
  controlRun: 'Depth offset and twist both zero. Both feeds have stopped at step 128.',
  ...samples.faces,
}, null, 2) + '\n', {headers:{'Content-Type':'application/json; charset=utf-8'}});
