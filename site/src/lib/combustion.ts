import { carryScalar, createGrid, step } from './buoyancy.ts';

// A teaching model in grid units. One unit of fuel burned raises that
// cell's excess temperature by one unit. Oxygen is assumed plentiful.
export const burner = {
  width: 82, height: 112, centerY: 7, radius: 13, strength: .05,
  ignition: .02, fraction: .25, cooling: .006,
  lastFeed: 100, steps: 160, outputEvery: 2,
} as const;

export function react(fuel: number, heat: number) {
  const burned = heat >= burner.ignition ? fuel * burner.fraction : 0;
  return { fuel: fuel - burned, heat: heat + burned, burned };
}

// Separate the local reaction from every other part of the update. The
// cells use the same rule as the plume, with transport and cooling paused.
export function reactionRow(preheatLeft = false) {
  let cells = [
    { fuel: .8, heat: preheatLeft ? .16 : 0 },
    { fuel: .8, heat: .16 },
    { fuel: 0, heat: .16 },
  ];
  const frames = [cells];
  for (let tick = 1; tick <= 4; ++tick) {
    cells = cells.map(({ fuel, heat }) => react(fuel, heat));
    frames.push(cells);
  }
  return frames;
}

export function initialFire() {
  const { width, height, centerY, radius } = burner;
  const grid = createGrid(width, height, radius, centerY);
  grid.heat = grid.heat.map(t => t * .35);
  return { grid, fuel: new Float64Array(grid.heat.length) };
}

type Fire = ReturnType<typeof initialFire>;

// A gently shifting feed near the floor adds fuel alone. No forced
// velocity, continuous heater, prescribed flame shape or soot field.
function supply(x: number, y: number, tick: number) {
  if (tick > burner.lastFeed) return 0;
  const dx = (x + .5 - burner.width / 2 - 3.8 * Math.sin(tick / 8)) / burner.radius;
  const dy = (y + .5 - burner.centerY) / 8;
  const t = Math.max(0, Math.min(1, 1.5 - Math.hypot(dx, dy)));
  return .036 * t * t * (3 - 2 * t);
}

export function burn({ grid, fuel }: Fire, tick: number) {
  const { width, height, stride } = grid;
  const heat = grid.heat.slice(), remaining = fuel.slice(), burned = new Float64Array(fuel.length);
  for (let y = 0; y < height; ++y) {
    for (let x = 0; x < width; ++x) {
      const i = x + y * stride;
      const cell = react(fuel[i] + supply(x, y, tick), heat[i]);
      heat[i] = cell.heat;
      remaining[i] = cell.fuel;
      burned[i] = cell.burned;
    }
  }
  return { grid: { ...grid, heat }, fuel: remaining, burned };
}

export function transport({ grid, fuel }: Fire): Fire {
  const { carried } = step(grid, burner.strength);
  const heat = carried.heat.map(t => (1 - burner.cooling) * t);
  return { grid: { ...carried, heat }, fuel: carryScalar(carried, fuel) };
}

// Capture all three fields immediately after reaction. Burned is a fresh
// measurement for this step only. It is never transported with the air.
export function* fireFrames() {
  const initial = initialFire();
  yield { tick: 0, ...initial, burned: new Float64Array(initial.fuel.length) };
  let state: Fire = initial;
  for (let tick = 1; tick <= burner.steps; ++tick) {
    const hot = burn(state, tick);
    if (tick % burner.outputEvery === 0) yield { tick, ...hot };
    if (tick < burner.steps) state = transport(hot);
  }
}
