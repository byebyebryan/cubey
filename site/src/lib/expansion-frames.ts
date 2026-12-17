import { fieldAtlas, vectors } from './buoyancy-frames.ts';
import { expansionFrames, pulse } from './expansion.ts';

export async function buildExpansion() {
  const { width, height, steps } = pulse;
  const side = Math.ceil(Math.sqrt(steps + 1));
  const panels = [0, 1].map(() => ({
    color: fieldAtlas(width, height, side),
    velocity: [] as number[][],
  }));
  for (const { tick, rising, spreading } of expansionFrames()) {
    [rising, spreading].forEach((grid, index) => {
      const { color, velocity } = panels[index];
      color.add(tick, grid.stride, grid.heat);
      velocity.push(vectors(grid));
    });
  }
  const fields = await Promise.all(panels.map(async ({ color, velocity }) =>
    ({ atlas: await color.encode(), velocity })));
  return { side, fields };
}
