import design from '../../../docs/notes/cubey-site-content-map.json';
import ledger from '../../media/manifest.json';

export interface Asset {
  id: string;
  file: string;
  kind: 'image' | 'video';
  width: number;
  height: number;
  thumbnail?: string;
  sha256: string;
  bytes: number;
  caption: string;
  credit: { label: string; url: string; author?: string; source?: string };
  provenance: Record<string, unknown>;
}
export interface Selection { poster: string; film?: string; preview?: string; gallery?: string[] }
export const media = ledger as unknown as { assets: Asset[]; selections: Record<string, Selection> };
export const assets = Object.fromEntries(media.assets.map(a => [a.id, a]));
export const subjects = design.families;
export const bands = design.browse_bands;
export const connections = design.connections;
const publicScope: Record<string,string> = {
  'stanford-dragon': 'Forward hybrid transmission is a fixed-thickness scene-color approximation. Fixed-quality RT uses four spatial samples per frame without reconstruction. Sampled RT is diagnostic: one fresh sample while moving, with a 256-sample target after stopping. It is not optical ground truth; fine glass shimmer remains during motion. Shadows are disabled consistently across these three captures.',
  'water-3d': 'A tank-scale liquid experiment with a reconstructed surface and whitewater. The long tank is the rendering domain.',
  'fire-3d': 'The film uses a turned Rolling feed in a wider simulation box at fixed dusk. The native demo also offers Compact Draft, Classic, and two spiral presets. The combustion model is a visual approximation.',
  'explosion-3d': 'The dusk film records two bursts and the wake they leave in the shared Pyro solver. The airflow cube study below shows where the sparse solver updates air and smoke as the plume expands.',
  'water-2d': 'The native demo can switch between Striped Lightbox, Two-Ink Relief Print, Dye Ribbon and Classic while the same water keeps moving.',
  'smoke-2d': 'In Bowed Plumes, a brief rotational impulse at contact redirects the wakes. The two dyes trace how the resulting folds spread through the grid.',
  'shallow-water': 'A surge travels through 222 m of winding channel. It rises 94 cm at the narrows and 70 cm at the outlet. Thin contours mark 30, 60 and 90 cm of rise. The camera lowers as the afternoon sun crosses the relief.',
  'terrain-rendering': 'Prepared heightfields and surface detail form the terrain backdrop. This scene uses a fixed focus; it does not demonstrate continuous traversal or live terrain generation.',
  'terrain-water': 'Water motion is replayed from a saved SynxFlow dataset. The sun and lighting follow a separate timeline, so the film is not a real-time solver demonstration.',
  'ocean-surface': 'This capture uses the Windy sea state. The renderer focuses on an open-water surface; shorelines, wakes and underwater rendering are outside this demo.',
  'atmosphere-light': 'Direct single scattering from air and aerosols, with ozone absorption and a sun disk. These views do not demonstrate global illumination or multiple-scattering transport.',
  'clouds': 'The camera views the cloud layer from the ground. Flying through clouds and orbital views are outside this scene.',
  'day-night': 'A complete accelerated solar day, from afternoon through sunset, night and daylight again. This is native recorded playback of the shared solar clock.',
  'night-sky': 'Procedural stars and a generated Milky Way are composed in the native sky renderer; the solar cycle controls their transition into daylight.',
  'robot': 'Playback of a saved authored construction, including additive and subtractive operations. This is a recorded native result.',
  'observatory': 'The intact view and architectural section use the same authored scene, camera and lighting. The film moves the camera around the finished building.',
  'canal-mill': 'An authored CSG scene. The film moves the camera; the wheel and canal water are static geometry.',
  'courtyard': 'An authored CSG scene with a still basin. The film is recorded camera motion.',
  'sdf-materials': 'Each solid uses its own continuous procedural material field. Glass samples the environment through a bounded interface path; it does not refract the neighboring solids.',
  'gltf-layers': 'This lamp is a representative example of anisotropy and clearcoat. The supported extension list below describes the renderer’s broader scope.',
  'gltf-motion': 'The Fox example shows core animation and skinning. A separate morph-target example is identified where shown. This is a single-asset renderer, with no animation editor.',
  'gltf-textures': 'This example shows authored UV placement. Cubey also supports PNG/JPEG and BasisU KTX2 textures. Draco/meshopt compression, arbitrary UV sets and material variants are outside the current renderer.',
};
const summaries: Record<string,string> = {
  'smoke-2d':'Follow a speck of dye, balance the flow through a cell and see why a plume curls.',
  'shallow-water':'A surge threads the narrows and spreads through a winding, shallow channel.',
  'terrain-rendering':'Ridges, valleys and fine surface detail take shape through light and self-shadowing.',
  'robot':'A robot takes shape as parts are added, joined and cut.',
  'gltf-layers':'Directional highlights and a clear coat reveal the authored surface of an imported barn lamp.',
  'gltf-optics':'Thickness and dispersion shape light through a grid of imported transparent prisms.',
  'gltf-motion':'A skinned Fox walks through its authored clip; a separate cube shows morph-target deformation.',
  'gltf-textures':'Authored UV transforms retain their placement across different material channels.',
};
const mediaCaptions: Record<string,string> = {
  'explosion-3d':'Two bursts at fixed dusk · 7-second recording at half speed.',
  'shallow-water':'Narrows and Sweep · 12-second offline CPU finite-volume capture.',
};
const filmLabels: Record<string,string> = {
  'shallow-water':'12-second offline CPU finite-volume capture, separate from native River V0',
};
const cueOverrides: Record<string,string[]> = {
  'shallow-water':['Finite volume','Inlet pulse','Height contours'],
  'gltf-layers':['Anisotropy','Clearcoat','Imported materials'],
  'gltf-optics':['Transmission','Volume thickness','Dispersion'],
  'gltf-textures':['UV0 and UV1','Texture transforms','Material channels'],
};
export const entries = design.entries.map(e => ({...e, summary:summaries[e.id]||e.summary, cues:cueOverrides[e.id]||e.cues, scope: publicScope[e.id] || e.boundary, mediaCaption:mediaCaptions[e.id], filmLabel:filmLabels[e.id]}));
export type Entry = typeof entries[number];
export const byId = Object.fromEntries(entries.map(e => [e.id,e]));
export const familyEntries = (id: string) => entries.filter(e => e.family === id);
export const primarySimulationEntries = familyEntries('simulation').filter(e => e.editorial_role !== 'study');
export const simulationStudyEntries = familyEntries('simulation').filter(e => e.editorial_role === 'study');
export const sourceURL = (e: Entry) => `https://github.com/byebyebryan/cubey/blob/main/${e.source}`;
export function rendererLabel(e: Entry): string | undefined {
  if(e.family==='raytracing')return 'Hardware RT';
  if(e.family==='sdf'||e.id==='sdf-materials')return 'SDF ray marching';
  if(e.family==='gltf'||e.id==='mesh-materials')return 'Forward PBR';
}
export function entryPath(e: Entry): string {
  if (e.planned_route) return e.planned_route;
  if (e.family === 'simulation' || e.family === 'sdf') return `/demos/${e.family}/${e.id}/`;
  return `/demos/${e.family}/${['terrain','atmosphere','materials','gltf'].includes(e.family) ? '#'+e.id : ''}`;
}
export function selected(id: string): Selection {
  const value=media.selections[id];
  if (!value) throw new Error(`No selected native media for ${id}`);
  return value;
}
export function asset(id: string): Asset {
  if (!assets[id]) throw new Error(`Unknown media asset ${id}`);
  return assets[id];
}
