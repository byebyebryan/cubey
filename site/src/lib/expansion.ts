import { carryScalar, carryVelocity, createGrid, lift, project, type Grid } from './buoyancy.ts';

// A prescribed volume change. The scalar tags warm gas (one in the
// core, zero outside). Its sum grows as that gas occupies more space.
export const pulse = {
  width: 96, height: 120, radius: 10, centerY: 34, lift: .055,
  rate: .09, duration: 20, steps: 80, outputEvery: 1,
} as const;

export function expand(grid: Grid, rate: number) {
  const flow = carryVelocity(grid);
  lift(flow, pulse.lift);
  const target = grid.heat.map(marker => rate * marker);
  project(flow, target);
  const heat = carryScalar(flow, grid.heat, 'open-marker');
  return { ...flow, heat };
}

export function* expansionFrames() {
  const { width, height, radius, centerY, steps, rate, duration } = pulse;
  let rising = createGrid(width, height, radius, centerY);
  let spreading = createGrid(width, height, radius, centerY);
  yield { tick: 0, rising, spreading };
  for (let tick = 1; tick <= steps; ++tick) {
    rising = expand(rising, 0);
    spreading = expand(spreading, tick <= duration ? rate : 0);
    yield { tick, rising, spreading };
  }
}

// Same pressure solve in a symmetric 3 × 3 grid. Omit buoyancy and
// transport to isolate the outflow caused by the center cell alone.
export function expansionPatch() {
  const grid = createGrid(3, 3, .5, 1.5);
  const target = grid.heat.map(marker => .4 * marker);
  project(grid, target);
  return { grid, target };
}
