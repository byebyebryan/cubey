import sharp from 'sharp';
import { comparePlumes, plume, type Grid } from './buoyancy.ts';

// A fixed, normalized scale. Each field uses one maximum across all frames.
const colors = [
  [0, 12, 28, 35], [.025, 28, 43, 49], [.12, 101, 47, 48],
  [.32, 205, 66, 28], [.59, 252, 124, 36], [.85, 255, 185, 65], [1, 255, 238, 178],
];
export function temperatureColor(t: number) {
  const upper = colors.findIndex(stop => stop[0] >= Math.min(t, 1));
  if (upper === 0) return colors[0].slice(1);
  const a = colors[upper - 1], b = colors[upper];
  const mix = (t - a[0]) / (b[0] - a[0]);
  return a.slice(1).map((channel, i) => Math.round(channel + mix * (b[i + 1] - channel)));
}

// Each snapshot occupies one tile. The same layout lets multiple fields
// share a scrubber and also works as a CSS background without JavaScript.
export function fieldAtlas(width: number, height: number, side: number,
                           color: (amount: number) => number[] = temperatureColor) {
  const palette = Array.from({ length: 256 }, (_, i) => color(i / 255));
  const pixels = Buffer.alloc(side * width * side * height * 3);
  function add(frame: number, stride: number, values: Float64Array, maximum = 1) {
    const left = (frame % side) * width;
    const top = Math.floor(frame / side) * height;
    for (let y = 0; y < height; ++y) {
      for (let x = 0; x < width; ++x) {
        const amount = values[y * stride + x] / maximum;
        const offset = ((top + height - y - 1) * side * width + left + x) * 3;
        pixels.set(palette[Math.round(Math.min(amount, 1) * 255)], offset);
      }
    }
  }
  async function encode() {
    const atlas = await sharp(pixels, { raw: { width: width * side, height: height * side, channels: 3 } })
      .png({ palette: true, dither: 0, effort: 4 }).toBuffer();
    return 'data:image/png;base64,' + atlas.toString('base64');
  }
  return { add, encode };
}

export const spacing = 12;

// Sample both velocity components at the same lattice point by averaging
// adjacent faces. Store hundredths of a cell per step, with y still upward.
export function vectors({ width, height, stride, u, v }: Grid) {
  const frame = [];
  for (let y = height - spacing / 2; y > 0; y -= spacing) {
    for (let x = spacing / 2; x < width; x += spacing) {
      const i = y * stride + x;
      frame.push(Math.round(50 * (u[i] + u[i - stride])), Math.round(50 * (v[i] + v[i - 1])));
    }
  }
  return frame;
}

// Compute the pair at build time. A single atlas keeps scrubbing immediate,
// with no requests or simulation work on the reader's device.
// A chapter and its legacy route share the same deterministic recording.
let frames: ReturnType<typeof renderFrames> | undefined;
export function buildComparison() {
  return frames ??= renderFrames();
}

async function renderFrames() {
  const { width, height } = plume;
  const count = plume.steps / plume.outputEvery + 1;
  const side = Math.ceil(Math.sqrt(count));
  const temperatures = fieldAtlas(width, height, side);
  const arrows: number[][] = [];
  let start: Float64Array | undefined;
  for (const { tick, passive, active } of comparePlumes()) {
    const initial = start ??= passive.heat;
    if (passive.heat.some((v, i) => v !== initial[i] || passive.u[i] || passive.v[i])) {
      throw new Error('The unforced patch must stay still to reuse its first frame.');
    }
    temperatures.add(tick / plume.outputEvery, active.stride, active.heat);
    arrows.push(vectors(active));
  }
  return { atlas: await temperatures.encode(), arrows, side, spacing };
}
