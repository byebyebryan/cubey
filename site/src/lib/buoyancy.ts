// Build-time teaching solver. Cell centers hold excess temperature above
// ambient. The horizontal and vertical velocities live on shared faces.
// y increases upward. Distances are in cells and time is in model steps.
export function createGrid(width: number, height: number, radius: number, centerY: number) {
  const stride = width + 1;
  const makeField = () => new Float64Array(stride * (height + 1));
  const heat = makeField(), u = makeField(), v = makeField();
  for (let y = 0; y < height; ++y) {
    for (let x = 0; x < width; ++x) {
      const distance = Math.hypot(x + .5 - width / 2, y + .5 - centerY);
      const t = Math.max(0, Math.min(1, 1.5 - distance / radius));
      heat[x + y * stride] = t * t * (3 - 2 * t);
    }
  }
  return { width, height, stride, heat, u, v };
}

export type Grid = ReturnType<typeof createGrid>;

// Sample any of the three staggered lattices in its own index coordinates.
function sample(a: Float64Array, stride: number, x: number, y: number, lastX: number, lastY: number) {
  const px = Math.min(Math.max(x, 0), lastX);
  const py = Math.min(Math.max(y, 0), lastY);
  const i = Math.min(Math.floor(px), lastX - 1), j = Math.min(Math.floor(py), lastY - 1);
  const k = i + j * stride;
  const s = px - i, t = py - j;
  return (1 - t) * ((1 - s) * a[k] + s * a[k + 1]) +
    t * ((1 - s) * a[k + stride] + s * a[k + stride + 1]);
}

export function carryVelocity({ width, height, stride, heat, u, v }: Grid): Grid {
  const nextU = new Float64Array(u.length), nextV = new Float64Array(v.length);
  for (let y = 0; y < height; ++y) {
    for (let x = 0; x < width; ++x) {
      const i = x + y * stride;
      if (x > 0) {
        const vy = (v[i] + v[i - 1] + v[i + stride] + v[i + stride - 1]) * .25;
        nextU[i] = sample(u, stride, x - u[i], y - vy, width, height - 1);
      }
      if (y > 0) {
        const vx = (u[i] + u[i + 1] + u[i - stride] + u[i - stride + 1]) * .25;
        nextV[i] = sample(v, stride, x - vx, y - v[i], width - 1, height);
      }
    }
  }
  return { width, height, stride, heat, u: nextU, v: nextV };
}

// Compute the local change first. A shared face gets the average change
// of the cells on either side. Keep those two views distinct in the diagram.
export function addedSpeed(grid: Grid, strength: number) {
  return grid.heat.map(warmth => strength * warmth);
}

export function lift(grid: Grid, strength: number) {
  const { width, height, stride, v } = grid;
  const added = addedSpeed(grid, strength);
  for (let y = 1; y < height; ++y) {
    for (let x = 0; x < width; ++x) {
      const i = x + y * stride;
      v[i] += .5 * (added[i] + added[i - stride]);
    }
  }
  return added;
}

// A sealed box balances inflow with outflow and keeps wall velocity zero.
// In the expansion study, both arms use open edges (zero pressure just
// outside) and supply the desired net outflow, including the zero control.
// Sweep alternating colors, sharing each correction across adjacent cells.
export function project({ width, height, stride, u, v }: Grid, target?: Float64Array) {
  const size = Math.max(width, height);
  const omega = 2 / (1 + Math.sin(Math.PI / size));
  for (let pass = 0; pass < 10 * size; ++pass) {
    let residual = 0;
    for (let parity = 0; parity < 2; ++parity) {
      for (let y = 0; y < height; ++y) {
        for (let x = (y + parity) % 2; x < width; x += 2) {
          const i = x + y * stride;
          const out = u[i + 1] - u[i] + v[i + stride] - v[i];
          const error = target ? out - target[i] : out;
          residual = Math.max(residual, Math.abs(error));
          const open = target ? 4 : 4 - Number(x === 0 || x === width - 1) - Number(y === 0 || y === height - 1);
          const correction = omega * error / open;
          if (target || x > 0) u[i] += correction;
          if (target || x < width - 1) u[i + 1] -= correction;
          if (target || y > 0) v[i] += correction;
          if (target || y < height - 1) v[i + stride] -= correction;
        }
      }
    }
    if (residual < 1e-7) return;
  }
  throw new Error('Buoyancy projection did not converge');
}

// Reconstruct a value at a face from its upstream cell. This is half
// the monotonized central slope. A local extremum gets a flat profile.
function halfSlope(a: number, b: number, c: number) {
  if (a < b && b < c) return Math.min(b - a, c - b, .25 * (c - a));
  if (a > b && b > c) return -Math.min(a - b, b - c, .25 * (a - c));
  return 0;
}

function fluxStep(grid: Grid, src: Float64Array, dt: number, marker: boolean) {
  const { width, height, stride, u, v } = grid;
  const dest = src.slice();
  for (let y = 0; y < height; ++y) {
    for (let x = 0; x < width; ++x) {
      const i = x + y * stride;
      if (marker) {
        // A label follows the gas as its volume changes. In flux form
        // Dm/Dt = 0 requires adding m div(u). Exiting gas carries its
        // label out. Entering ambient gas has m=0.
        let rate = u[i + 1] - u[i] + v[i + stride] - v[i];
        if (x === 0) rate += Math.min(u[i], 0);
        if (x === width - 1) rate -= Math.max(u[i + 1], 0);
        if (y === 0) rate += Math.min(v[i], 0);
        if (y === height - 1) rate -= Math.max(v[i + stride], 0);
        dest[i] += src[i] * dt * rate;
      }
      // Share each interior transfer between the two cells.
      if (x > 0) {
        const speed = u[i];
        const k = speed > 0 ? i - 1 : i;
        const slope = k === y * stride || k === y * stride + width - 1 ? 0 :
          halfSlope(src[k - 1], src[k], src[k + 1]);
        const amount = dt * speed * (src[k] + Math.sign(speed) * slope);
        dest[i] += amount;
        dest[i - 1] -= amount;
      }
      if (y > 0) {
        const speed = v[i];
        const k = speed > 0 ? i - stride : i;
        const slope = k < stride || k >= (height - 1) * stride ? 0 :
          halfSlope(src[k - stride], src[k], src[k + stride]);
        const amount = dt * speed * (src[k] + Math.sign(speed) * slope);
        dest[i] += amount;
        dest[i - stride] -= amount;
      }
    }
  }
  return dest;
}

// Temperature and unburned fuel travel on the same projected faces.
export function carryScalar(grid: Grid, values: Grid['heat'], mode: 'closed' | 'open-marker' = 'closed') {
  const { width, height, stride, u, v } = grid;
  let outflow = 0;
  for (let y = 0; y < height; ++y) {
    for (let x = 0; x < width; ++x) {
      const i = x + y * stride;
      const flux = Math.max(0, u[i + 1]) - Math.min(0, u[i]) +
        Math.max(0, v[i + stride]) - Math.min(0, v[i]);
      outflow = Math.max(outflow, flux);
    }
  }

  // Limit each substep to half a cell volume of outgoing flow. Two
  // forward sweeps averaged with the original give a second-order
  // Runge–Kutta update. At rest there are no transfers.
  const substeps = Math.ceil(2 * outflow);
  for (let n = 0; n < substeps; n++) {
    const first = fluxStep(grid, values, 1 / substeps, mode === 'open-marker');
    const second = fluxStep(grid, first, 1 / substeps, mode === 'open-marker');
    for (let i = 0; i < values.length; i++) second[i] = .5 * (values[i] + second[i]);
    values = second;
  }
  return values;
}

export function step(grid: Grid, strength: number) {
  const balanced = carryVelocity(grid);
  const added = lift(balanced, strength);
  project(balanced);
  const carried = { ...balanced, heat: carryScalar(balanced, balanced.heat) };
  return { added, balanced, carried };
}

export const plume = {
  width: 108, height: 120, radius: 15, centerY: 26, strength: .04,
  steps: 160, outputEvery: 2,
} as const;

// Integrate both controls, including the passive case. Rendering can reuse
// the first frame on the left only while that run stays exactly stationary.
export function* comparePlumes() {
  const { width, height, radius, centerY, steps, strength, outputEvery } = plume;
  let passive = createGrid(width, height, radius, centerY);
  let active = createGrid(width, height, radius, centerY);
  for (let tick = 0; tick <= steps; ++tick) {
    if (tick % outputEvery === 0) yield { tick, passive, active };
    if (tick === steps) break;
    passive = step(passive, 0).carried;
    active = step(active, strength).carried;
  }
}

// Enlarge the first update in a separate, coarser box. The last view
// isolates only the next increment of velocity due to buoyancy.
export const patchStrength = 3.2;
export function firstLift() {
  const rest = createGrid(7, 7, 1.18, 2.5);
  const { added, balanced, carried } = step(rest, patchStrength);
  return [
    { grid: rest },
    { grid: rest, added },
    { grid: balanced },
    { grid: carried },
    { grid: carried, added: addedSpeed(carried, patchStrength) },
  ];
}
