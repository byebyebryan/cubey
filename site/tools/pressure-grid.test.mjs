import assert from 'node:assert/strict';
import test from 'node:test';
import { DIVERGENCE, GRID_SIZE } from '../public/scripts/jacobi-grid.js';
import {
  BELOW_INDEX,
  CENTER_INDEX,
  ORIGINAL_SHARED_FLOW,
  PATCH_SIZE,
  PRESSURE_PASSES,
  carryDye,
  cellBalance,
  correctedFluxes,
  dyeFrames,
  faceFluxes,
  patchCells,
  patchFaces,
  pressureHistory,
} from '../public/scripts/pressure-patch.js';

test('the teaching patch matches the GPU disclosure on one fixed-zero 5 by 5 grid', () => {
  assert.equal(PATCH_SIZE, GRID_SIZE);
  assert.equal(PATCH_SIZE, 5);
  assert.equal(patchCells.length, 25);
  assert.equal(patchFaces.length, 40);
  assert.equal(CENTER_INDEX, 12);
  assert.equal(BELOW_INDEX, 17);
  assert.equal(pressureHistory.length, PRESSURE_PASSES + 1);
  assert.equal(PRESSURE_PASSES, 32);

  const shared = patchFaces.filter((face) => face.shared);
  assert.equal(shared.length, 1);
  assert.deepEqual([shared[0].from, shared[0].to], [CENTER_INDEX, BELOW_INDEX]);
  assert.equal(DIVERGENCE[CENTER_INDEX], ORIGINAL_SHARED_FLOW);
  assert.equal(DIVERGENCE[BELOW_INDEX], -ORIGINAL_SHARED_FLOW);

  for (const pressure of pressureHistory) {
    for (const cell of patchCells.filter(({ boundary }) => boundary)) {
      assert.equal(pressure[cell.index], 0, `outer cell ${cell.index} remains fixed at zero`);
    }
  }
});

test('the first two Jacobi passes revise C from +0.34 to +0.25', () => {
  const [start, first, second] = pressureHistory;
  assert(start.every((value) => value === 0));
  assert.equal(first[CENTER_INDEX], 0.3375);
  assert.equal(first[BELOW_INDEX], -0.3375);
  assert.equal(second[CENTER_INDEX].toFixed(4), '0.2531');
  assert.equal(second[BELOW_INDEX].toFixed(4), '-0.2531');
  assert.equal(second[CENTER_INDEX + 1].toFixed(5), '0.08438');
});

test('the 32-pass correction leaves three exits and matches inflow to two decimals', () => {
  const finalPressure = pressureHistory.at(-1);
  const fluxes = faceFluxes(finalPressure);
  const shared = fluxes.find((face) => face.shared);
  const balance = cellBalance(fluxes);

  assert.equal(fluxes.length, 40);
  assert.equal(shared.before, -1.35);
  assert.equal(shared.correction.toFixed(2), '0.61');
  assert.equal(shared.after.toFixed(2), '-0.74');
  assert.equal(balance.incoming.toFixed(2), '0.74');
  assert.equal(balance.outgoing.toFixed(2), '0.74');
  assert.equal(balance.exits.length, 3);
  assert(balance.exits.every(({ face }) => !face.shared));
  assert(balance.exits.every(({ face }) => face.from === CENTER_INDEX || face.to === CENTER_INDEX));

  for (const face of fluxes) {
    assert.equal(face.after, face.before + face.correction);
  }
});

test('the measure stage counts only the original upward inflow', () => {
  const balance = cellBalance(faceFluxes(pressureHistory[0]));
  assert.equal(balance.incoming, 1.35);
  assert.equal(balance.outgoing, 0);
  assert.equal(balance.exits.length, 0);
});

test('the same dye starts below C in both patches and stays there with no push', () => {
  const still = carryDye(correctedFluxes.map(face => ({ ...face, after: 0 })));
  assert.equal(still.length, 4);
  const initial = patchCells.map(cell => Number(cell.index === BELOW_INDEX));
  assert.deepEqual(dyeFrames[0].map(c => c.dye), initial);
  for (const frame of still) assert.deepEqual(frame.map(c => c.dye), initial);
});

test('the first backtrace uses both corrected vertical faces, independent of face order', () => {
  const { edges } = cellBalance(correctedFluxes);
  const top = edges.find(({ face }) => face.axis === 'v' && face.to === CENTER_INDEX).face.after;
  const bottom = edges.find(({ face }) => face.shared).face.after;
  assert.equal(top.toFixed(3), '-0.229');
  assert.equal(bottom.toFixed(3), '-0.735');
  const c = dyeFrames[1][CENTER_INDEX];
  assert.equal(c.u, 0);
  assert.equal(c.v, (top + bottom) / 2);
  assert.equal(c.v.toFixed(3), '-0.482');
  assert(Math.abs(c.dye + c.v) < 1e-12);
  assert.equal(Math.round(c.dye * 100), 48);
  assert.deepEqual(carryDye(correctedFluxes.toReversed()), dyeFrames);
});

test('three dye steps sample the previous frame, with a clear rim and fixed velocities', () => {
  assert.equal(dyeFrames.length, 4);
  assert.deepEqual(dyeFrames.map(frame => frame[CENTER_INDEX].dye.toFixed(3)), ['0.000', '0.482', '0.488', '0.370']);
  for (const { index, boundary } of patchCells) {
    for (const frame of dyeFrames) {
      assert.equal(frame[index].u, dyeFrames[0][index].u);
      assert.equal(frame[index].v, dyeFrames[0][index].v);
      assert(frame[index].dye >= 0 && frame[index].dye <= 1);
      if (boundary) assert.equal(frame[index].dye, 0);
    }
  }
  for (const exit of [CENTER_INDEX - 1, CENTER_INDEX + 1, CENTER_INDEX - PATCH_SIZE]) {
    assert.equal(dyeFrames[1][exit].dye, 0, 'no in-place propagation');
    assert(dyeFrames[2][exit].dye > 0);
    assert(dyeFrames[3][exit].dye > dyeFrames[2][exit].dye);
  }
});
