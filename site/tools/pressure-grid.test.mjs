import assert from 'node:assert/strict';
import test from 'node:test';
import { DIVERGENCE, GRID_SIZE } from '../public/scripts/jacobi-grid.js';
import {
  BELOW_INDEX,
  CENTER_INDEX,
  ORIGINAL_SHARED_FLOW,
  PATCH_SIZE,
  PRESSURE_PASSES,
  cellBalance,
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
