import {
  BELOW_INDEX,
  CENTER_INDEX,
  GRID_SIZE,
  ORIGINAL_SHARED_FLOW,
  ZERO_PRESSURE,
  updatePressure,
} from './jacobi-grid.js';
import { sample, traceBack } from './advection-grid.js';

export { BELOW_INDEX, CENTER_INDEX, ORIGINAL_SHARED_FLOW };
export const PATCH_SIZE = GRID_SIZE;
export const PRESSURE_PASSES = 32;

export const patchCells = Array.from({ length: PATCH_SIZE * PATCH_SIZE }, (_, index) => {
  const x = index % PATCH_SIZE;
  const y = Math.floor(index / PATCH_SIZE);
  return {
    index,
    x,
    y,
    boundary: x === 0 || y === 0 || x === PATCH_SIZE - 1 || y === PATCH_SIZE - 1,
  };
});

export const patchFaces = patchCells.flatMap(({ x, y }, from) => {
  const faces = [];
  if (x + 1 < PATCH_SIZE) {
    faces.push({
      axis: 'u',
      x: x + 1,
      y: y + 0.5,
      from,
      to: from + 1,
      shared: false,
    });
  }
  if (y + 1 < PATCH_SIZE) {
    const to = from + PATCH_SIZE;
    faces.push({
      axis: 'v',
      x: x + 0.5,
      y: y + 1,
      from,
      to,
      shared: from === CENTER_INDEX && to === BELOW_INDEX,
    });
  }
  return faces;
});

export const pressureHistory = [ZERO_PRESSURE];
for (let pass = 1; pass <= PRESSURE_PASSES; pass += 1) {
  pressureHistory.push(updatePressure(pressureHistory[pass - 1]));
}

export function faceFluxes(pressure) {
  return patchFaces.map((face) => {
    const before = face.shared ? ORIGINAL_SHARED_FLOW : 0;
    const correction = pressure[face.from] - pressure[face.to];
    return {
      ...face,
      before,
      correction,
      after: before + correction,
    };
  });
}

/** @param {ReturnType<typeof faceFluxes>} fluxes */
export function cellBalance(fluxes, cellIndex = CENTER_INDEX) {
  const edges = fluxes.flatMap((face) => {
    if (face.from !== cellIndex && face.to !== cellIndex) return [];
    const outward = face.from === cellIndex ? face.after : -face.after;
    return [{ face, outward }];
  });
  const incoming = edges.reduce((sum, edge) => sum + Math.max(0, -edge.outward), 0);
  const outgoing = edges.reduce((sum, edge) => sum + Math.max(0, edge.outward), 0);
  return {
    incoming,
    outgoing,
    exits: edges.filter(({ outward }) => outward > 0),
    edges,
  };
}

export const initialFluxes = faceFluxes(pressureHistory[0]);
export const correctedFluxes = faceFluxes(pressureHistory[PRESSURE_PASSES]);

// The source has stopped. Average opposite face velocities at each center
// once, then reuse the advection lesson's backtrace with that field held fixed.
/** @param {ReturnType<typeof faceFluxes>} fluxes */
export function carryDye(fluxes) {
  const start = patchCells.map(({ index, boundary }) => {
    const cell = { u: 0, v: 0, dye: Number(index === BELOW_INDEX) };
    if (!boundary) {
      for (const { face } of cellBalance(fluxes, index).edges) {
        if (face.axis === 'u') cell.u += face.after / 2;
        else cell.v += face.after / 2;
      }
    }
    return cell;
  });
  const frames = [start];
  for (let step = 1; step <= 3; step++) {
    const old = frames[step - 1];
    frames.push(patchCells.map(cell => {
      const velocity = start[cell.index];
      if (cell.boundary) return velocity; // The rim stays clear.
      const { x, y } = traceBack(cell, velocity);
      const { dye } = sample(old, x, y, PATCH_SIZE, PATCH_SIZE);
      return { ...velocity, dye };
    }));
  }
  return frames;
}

export const dyeFrames = carryDye(correctedFluxes);
