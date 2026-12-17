import assert from 'node:assert/strict';
import test from 'node:test';
import {
  carryScalar, comparePlumes, createGrid, firstLift, lift, patchStrength, plume, project, step,
} from '../src/lib/buoyancy.ts';

function balances({ width, height, stride, u, v, heat }) {
  let total = 0, moment = 0, imbalance = 0;
  for (let y = 0; y < height; ++y) {
    assert.equal(u[y * stride], 0);
    assert.equal(u[y * stride + width], 0);
    for (let x = 0; x < width; ++x) {
      const i = x + y * stride;
      const outflow = u[i + 1] - u[i] + v[i + stride] - v[i];
      imbalance = Math.max(imbalance, Math.abs(outflow));
      total += heat[i];
      moment += heat[i] * (y + .5);
    }
  }
  for (let x = 0; x < width; ++x) {
    assert.equal(v[x], 0);
    assert.equal(v[height * stride + x], 0);
  }
  return { total, center: moment / total, imbalance };
}

test('each cell contributes lift to the shared edges above and below it', () => {
  const g = createGrid(7, 7, 1, 2.5);
  const i = 3 + 2 * g.stride;
  g.heat.fill(0);
  g.heat[i] = .5;
  const added = lift(g, .04);
  assert.deepEqual(added.filter(Boolean), Float64Array.of(.02));
  assert.equal(g.v[i], .01);
  assert.equal(g.v[i + g.stride], .01);
  assert.equal(g.v.filter(Boolean).length, 2);
  assert(g.u.every(v => v === 0));
  assert.equal(balances(g).imbalance, .01);
  project(g);
  assert(balances(g).imbalance < 1e-6);
  assert(g.v[i] > 0 && g.v[i - 2] < 0 && g.v[i + 2] < 0);
});

test('a uniformly warm closed box has no sustained lift relative to its surroundings', () => {
  const g = createGrid(10, 8, 2, 4);
  g.heat.fill(1);
  const { carried } = step(g, plume.strength);
  assert(carried.u.every(v => Math.abs(v) < 1e-6));
  assert(carried.v.every(v => Math.abs(v) < 1e-6));
  assert(Math.abs(balances(carried).total - 80) < 1e-10);
});

test('a shared edge carries warmth in either direction without creating or losing it', () => {
  for (const direction of [1, -1]) {
    const g = createGrid(5, 5, 1, 2.5);
    const left = 2 + g.stride * 2;
    const from = direction === 1 ? left : left + 1;
    g.heat.fill(0);
    g.heat[from] = 1;
    g.u[left + 1] = .3 * direction;
    const after = carryScalar(g, g.heat);
    assert(after[from] < 1 && after[from + direction] > 0);
    assert.equal(after[from] + after[from + direction], 1);
    assert.equal(after.filter(Boolean).length, 2);
    assert.equal(g.heat[from], 1);
  }
});

test('the teaching grid changes velocity first, then carries warmth and moves the next lift', () => {
  const [rest, push, balance, carry, next] = firstLift();
  const { heat, stride } = rest.grid;
  const i = heat.indexOf(1);
  assert(heat.filter(t => t === 1).length === 1);
  assert(rest.grid.u.every(v => v === 0) && rest.grid.v.every(v => v === 0));
  assert.deepEqual(push.added, heat.map(t => patchStrength * t));
  assert.deepEqual(balance.grid.heat, heat);
  assert(balances(balance.grid).imbalance < 1e-6);
  assert.deepEqual(carry.grid.u, balance.grid.u);
  assert.deepEqual(carry.grid.v, balance.grid.v);
  assert(Math.abs(balances(carry.grid).total - balances(rest.grid).total) < 1e-12);
  assert.equal(carry.grid.heat.indexOf(Math.max(...carry.grid.heat)), i + stride);
  assert.deepEqual(next.added, carry.grid.heat.map(t => patchStrength * t));
  assert.equal(next.added.indexOf(Math.max(...next.added)), i + stride);
});

test('the synchronized runs differ only in buoyancy and preserve total warmth through both rolls', () => {
  let initial, last;
  let expectedTick = 0;
  for (const { tick, passive, active } of comparePlumes()) {
    assert.equal(tick, expectedTick);
    expectedTick += plume.outputEvery;
    if (tick === 0) {
      assert.deepEqual(passive, active);
      initial = passive;
    }
    assert.deepEqual(passive, initial);
    assert(active.heat.every(t => t >= 0 && t <= 1.00001));
    const { total, center, imbalance } = balances(active);
    assert(Math.abs(total - balances(initial).total) < 1e-9);
    assert(imbalance < 1e-6);
    if (last) assert(center > last.center);
    last = { center, tick };
  }
  assert.equal(last.tick, plume.steps);
  assert(last.center > plume.height * .6 && last.center < plume.height * .7);
});
