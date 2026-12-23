import { asset, selected } from '../data/catalog';

// Only permanent public pages belong here. Old lesson paths use the same
// canonical path, poster and counter as the corresponding lesson.
const pages: Record<string, [code: string, scene: string]> = {
  '/': ['cubey', 'ocean-surface'],
  '/about/': ['c-about', 'ocean-surface'],
  '/credits/': ['c-credits', 'observatory'],
  '/demos/': ['c-demos', 'ocean-surface'],
  '/demos/atmosphere/': ['c-atmosphere', 'atmosphere-light'],
  '/demos/gltf/': ['c-gltf', 'mesh-materials'],
  '/demos/materials/': ['c-materials', 'mesh-materials'],
  '/demos/ocean/': ['c-ocean', 'ocean-surface'],
  '/demos/raytracing/': ['c-raytracing', 'ocean-surface'],
  '/demos/terrain/': ['c-terrain', 'terrain-rendering'],
  '/demos/sdf/': ['c-sdf', 'observatory'],
  '/demos/sdf/canal-mill/': ['c-canal-mill', 'canal-mill'],
  '/demos/sdf/courtyard/': ['c-courtyard', 'courtyard'],
  '/demos/sdf/inside-a-solid/': ['c-inside-a-solid', 'robot'],
  '/demos/sdf/observatory/': ['c-observatory', 'observatory'],
  '/demos/sdf/robot/': ['c-robot', 'robot'],
  '/demos/simulation/': ['c-simulation', 'smoke-2d'],
  '/demos/simulation/bowed-plumes/': ['c-bowed-plumes', 'smoke-2d'],
  '/demos/simulation/explosion-3d/': ['c-explosion-3d', 'explosion-3d'],
  '/demos/simulation/fire-3d/': ['c-fire-3d', 'fire-3d'],
  '/demos/simulation/first-bloom/': ['c-first-bloom', 'explosion-2d'],
  '/demos/simulation/last-flame/': ['c-last-flame', 'fire-2d'],
  '/demos/simulation/shallow-water/': ['c-shallow-water', 'shallow-water'],
  '/demos/simulation/smoke-3d/': ['c-smoke-3d', 'smoke-3d'],
  '/demos/simulation/water-2d/': ['c-water-2d', 'water-2d'],
  '/demos/simulation/water-3d/': ['c-water-3d', 'water-3d'],
  '/lessons/': ['c-lessons', 'observatory'],
  '/lessons/fluids/flow/': ['c-flow', 'smoke-2d'],
  '/lessons/fluids/curl/': ['c-curl', 'smoke-2d'],
  '/lessons/fluids/viscosity/': ['c-viscosity', 'smoke-2d'],
  '/lessons/fluids/buoyancy/': ['c-buoyancy', 'fire-2d'],
  '/lessons/fluids/combustion/': ['c-combustion', 'fire-2d'],
  '/lessons/fluids/expansion/': ['c-expansion', 'explosion-2d'],
  '/lessons/fluids/depth/': ['c-depth', 'smoke-3d'],
};

export const routes = Object.keys(pages);

export function discover(path: string) {
  if (path === '/demos/sdf/guardian/') return { code: 'c-guardian', image: undefined };
  const [code, scene] = pages[path];
  // Social embeds can appear away from the credits. Reuse only project-owned
  // stills from the checked ledger, including for the general workshop cards.
  const image = asset(selected(scene).poster);
  if (image.kind !== 'image' || !/^Cubey (original media|render) · MIT$/.test(image.credit.label)) {
    throw new Error('Expected a Cubey-owned social poster for ' + path);
  }
  return { code, image };
}

export function absolute(path: string, site: URL) {
  return new URL(import.meta.env.BASE_URL.replace(/\/$/, '') + path, site);
}
