import assert from 'node:assert/strict';
import test from 'node:test';
import { diffuseRows, rowSteps, shearRows } from '../src/lib/velocity-rows.ts';

test('the three independent updates start from one sliding row', () => {
  const initial = [0, 0, 0, 1, 0, 0, 0];
  for (const speeds of Object.values(rowSteps[0])) assert.deepEqual(speeds, initial);
  assert.deepEqual(rowSteps[1].advection, initial);
  assert.deepEqual(rowSteps[1].viscosity, [0, 0, .2, .6, .2, 0, 0]);
  assert.deepEqual(rowSteps[1].damping, [0, 0, 0, .8, 0, 0, 0]);
});

test('only viscosity starts new rows and it conserves momentum across all three steps', () => {
  assert.equal(rowSteps.length, 4);
  for (const [step, { advection, viscosity, damping }] of rowSteps.entries()) {
    assert.deepEqual(advection, rowSteps[0].advection);
    assert.deepEqual(viscosity, [...viscosity].reverse());
    assert.equal(viscosity.filter(v => v > 0).length, 2 * step + 1);
    assert.ok(Math.abs(viscosity.reduce((total, v) => total + v, 0) - 1) < 1e-12);
    assert.deepEqual(damping, advection.map(v => v * .8 ** step));
  }
});

test('equal center speeds can have different local curl and different viscous changes', () => {
  const strip = rowSteps[0].viscosity.slice(2, 5);
  // With upward y and no vertical motion, curl is minus the central difference of u.
  const curl = ([above, , below]) => (below - above) / 2;
  assert.equal(strip[1], shearRows[1]);
  assert.equal(curl(strip), 0);
  assert.equal(curl(shearRows), -.5);
  assert.equal(diffuseRows(strip)[1], .6);
  assert.equal(diffuseRows(shearRows)[1], 1);
});
