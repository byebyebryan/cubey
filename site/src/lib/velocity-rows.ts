// Both illustrations use uniform horizontal velocities and zero vertical
// velocity. A backtrace stays in its row and samples the same speed anywhere.
export const shearRows = [1.5, 1, 0.5] as const;
const initial = [0, 0, 0, 1, 0, 0, 0];
export const rowSteps = [{ advection: initial, viscosity: initial, damping: initial }];

export function diffuseRows(speeds: readonly number[]) {
  return speeds.map((speed, i) =>
    speed + 0.2 * ((speeds[i - 1] ?? 0) + (speeds[i + 1] ?? 0) - 2 * speed));
}

// Rows outside the grid are still. In three steps the original motion can
// reach the two outermost rows without spreading past them.
for (let step = 1; step <= 3; step++) {
  const old = rowSteps[step - 1];
  rowSteps.push({
    advection: old.advection,
    viscosity: diffuseRows(old.viscosity),
    damping: old.damping.map(speed => 0.8 * speed),
  });
}
