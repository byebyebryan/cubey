import { burner, fireFrames } from './combustion.ts';
import { fieldAtlas, temperatureColor } from './buoyancy-frames.ts';

// Fixed scales in model units. Lift low intensities so the narrow reaction
// zone stays legible. A zero value has the same background on all three fields.
export const burnScale = .14;
export const heatScale = 1.7;
export const fuelScale = .64;
export const guideRow = 36;
export const fuelPatch = { x: 29, y: 6, size: 3, compareAt: 40 } as const;
// A fixed crop around the same nine cells, in grid coordinates from the floor.
export const closeUp = { x: 23, y: 2, width: 15, height: 11 } as const;

// In the close-up, cooler cells near ignition also need to be legible.
export const heatColor = (value: number) => temperatureColor(Math.sqrt(value));

export function fuelColor(value: number) {
  const t = Math.sqrt(value);
  return [12 + 110 * t, 28 + 190 * t, 35 + 184 * t].map(Math.round);
}

// Gold distinguishes the amount consumed this step from the orange heat field.
export function burnColor(value: number) {
  const t = Math.sqrt(value);
  return [12 + 243 * Math.min(1, 1.74 * t), 28 + 222 * Math.min(1, 1.36 * t),
    35 + 164 * t * t].map(Math.round);
}

// Read the same fixed cells for every frame, before quantization.
export function samplePatch(stride: number, fuel: Float64Array, burned: Float64Array, heat: Float64Array) {
  let lit = 0, cold = 0, remaining = 0;
  for (let y = fuelPatch.y; y < fuelPatch.y + fuelPatch.size; ++y) {
    for (let x = fuelPatch.x; x < fuelPatch.x + fuelPatch.size; ++x) {
      const i = y * stride + x;
      if (burned[i] > 0) lit++;
      if (heat[i] < burner.ignition) cold++;
      remaining += fuel[i];
    }
  }
  return { lit, cold, remaining };
}

function total(field: Float64Array, start = 0) {
  return field.subarray(start).reduce((sum, value) => sum + value, 0);
}

// A chapter and its legacy route share the same deterministic recording.
let frames: ReturnType<typeof renderFrames> | undefined;
export function buildFire() {
  return frames ??= renderFrames();
}

async function renderFrames() {
  const { width, height, steps, outputEvery, lastFeed } = burner;
  const side = Math.ceil(Math.sqrt(steps / outputEvery + 1));
  const burn = fieldAtlas(width, height, side, burnColor);
  const heat = fieldAtlas(width, height, side, heatColor);
  const remaining = fieldAtlas(width, height, side, fuelColor);
  const samples = [];
  let burnAbove = 0, heatAbove = 0, burnAtCut = 0, heatAtCut = 0;
  let burnAtEnd = 0, heatAtEnd = 0;
  for (const { tick, grid, burned, fuel } of fireFrames()) {
    const frame = tick / outputEvery;
    burn.add(frame, grid.stride, burned, burnScale);
    heat.add(frame, grid.stride, grid.heat, heatScale);
    remaining.add(frame, grid.stride, fuel, fuelScale);
    samples.push(samplePatch(grid.stride, fuel, burned, grid.heat));
    if (tick === lastFeed) {
      burnAtCut = total(burned);
      heatAtCut = total(grid.heat);
      burnAbove = total(burned, guideRow * grid.stride) / burnAtCut;
      heatAbove = total(grid.heat, guideRow * grid.stride) / heatAtCut;
    }
    if (tick === steps) {
      burnAtEnd = total(burned);
      heatAtEnd = total(grid.heat);
    }
  }
  const coolFrame = samples.findIndex(({ cold }, frame) =>
    frame * outputEvery > fuelPatch.compareAt && cold === fuelPatch.size ** 2);
  if (coolFrame < 0 || coolFrame * outputEvery >= lastFeed) {
    throw new Error('The marked patch must cool below ignition while the supply is still on.');
  }
  return {
    side, samples, coolBy: coolFrame * outputEvery, fields: await Promise.all([burn.encode(), heat.encode(), remaining.encode()]),
    burnAbove, heatAbove, burnLeft: burnAtEnd / burnAtCut, heatLeft: heatAtEnd / heatAtCut,
  };
}
