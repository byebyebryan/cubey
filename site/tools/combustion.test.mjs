import test from 'node:test';
import assert from 'node:assert/strict';
import { burn, burner, fireFrames, initialFire, react, reactionRow, transport } from '../src/lib/combustion.ts';
import { burnScale, heatScale, fuelScale, fuelPatch, guideRow, samplePatch, closeUp, burnColor, fuelColor, heatColor } from '../src/lib/combustion-frames.ts';

const sum = a => a.reduce((total, value) => total + value, 0);
const close = (a, b) => assert(Math.abs(a - b) < 1e-9, `${a} differs from ${b}`);

test('reaction needs both fuel and sufficient temperature, and consumes only local fuel', () => {
  assert.deepEqual(react(.8, burner.ignition / 2), { fuel: .8, heat: burner.ignition / 2, burned: 0 });
  assert.deepEqual(react(0, .4), { fuel: 0, heat: .4, burned: 0 });
  const cell = react(.8, burner.ignition);
  close(cell.burned, .2);
  close(cell.fuel, .6);
  close(cell.heat, burner.ignition + .2);

  const cold = initialFire();
  cold.grid.heat.fill(0);
  const result = burn(cold, 1);
  assert(sum(result.fuel) > 0);
  assert.equal(sum(result.grid.heat), 0);
  assert.equal(sum(result.burned), 0);
  assert.equal(sum(cold.fuel), 0, 'the feed cannot change past frames');
});

test('the middle cell uses the same rule four times and preheating affects only the left cell', () => {
  const ordinary = reactionRow(), heated = reactionRow(true);
  assert.equal(ordinary.length, 5);
  for (let n = 0; n < ordinary.length; ++n) {
    const [left, middle, right] = ordinary[n];
    close(middle.fuel, .8 * .75 ** n);
    close(middle.heat + middle.fuel, .96);
    close(left.fuel, .8); close(left.heat, 0);
    close(right.fuel, 0); close(right.heat, .16);
    assert.deepEqual(heated[n], [middle, middle, right]);
  }
});

test('fuel and temperature travel on the same faces, while burning is measured anew', () => {
  const state = initialFire();
  state.fuel.set(state.grid.heat);
  const before = state.fuel.slice();
  const next = transport(state);
  assert.notDeepEqual(next.fuel, before);
  close(sum(next.fuel), sum(before));
  assert.deepEqual(next.grid.heat, next.fuel.map(v => v * (1 - burner.cooling)));
  assert.deepEqual(state.fuel, before);
  const hot = burn(next, burner.lastFeed);
  const off = burn(next, burner.lastFeed + 1);
  assert(sum(hot.fuel) + sum(hot.burned) > sum(next.fuel));
  close(sum(off.fuel) + sum(off.burned), sum(next.fuel));
  close(sum(off.grid.heat), sum(next.grid.heat) + sum(off.burned));
  for (let i = 0; i < next.fuel.length; ++i) {
    const expected = react(next.fuel[i], next.grid.heat[i]);
    assert.equal(off.burned[i], expected.burned);
    assert.equal(off.fuel[i], expected.fuel);
    assert.equal(off.grid.heat[i], expected.heat);
  }
});

test('the cutoff separates burning from stored warmth and shows more fuel in a cool patch', () => {
  let tick = 0, cutoff, last, earlierFuel;
  for (const frame of fireFrames()) {
    assert.equal(frame.tick, tick);
    tick += burner.outputEvery;
    const { fuel, burned, grid: { heat, stride } } = frame;
    assert(fuel.every(x => x >= 0 && x <= fuelScale));
    const { x, y, size, compareAt } = fuelPatch;
    if (frame.tick >= compareAt && frame.tick <= burner.lastFeed) {
      const patch = samplePatch(stride, fuel, burned, heat);
      assert(patch.remaining > 0);
      assert.equal(patch.cold + patch.lit, size ** 2);
      assert.equal(patch.lit === 0, frame.tick >= 68);
      if (frame.tick === 64) assert.equal(patch.lit, 4);
    }
    if (frame.tick === compareAt || frame.tick === burner.lastFeed) {
      const indices = Array.from({ length: size * size }, (_, n) =>
        (y + Math.floor(n / size)) * stride + x + n % size);
      const patch = samplePatch(stride, fuel, burned, heat);
      close(patch.remaining, sum(indices.map(i => fuel[i])));
      if (frame.tick === compareAt) {
        assert.equal(patch.lit, indices.length);
        assert(indices.every(i => burned[i] > 0));
        earlierFuel = indices.map(i => fuel[i]);
      } else {
        assert.equal(patch.cold, indices.length);
        assert.equal((patch.remaining / sum(earlierFuel)).toFixed(1), '4.6');
        assert(indices.every(i => burned[i] === 0 && heat[i] < burner.ignition));
        assert(indices.every((i, n) => fuel[i] > earlierFuel[n]));
      }
    }
    assert(heat.every(x => x >= 0 && x <= heatScale));
    assert(burned.every(x => x >= 0 && x <= burnScale));
    if (!frame.tick) {
      assert.equal(sum(fuel) + sum(burned), 0);
      assert(sum(heat) > 0);
    }
    const moment = heat.reduce((total, v, i) => total + v * (Math.floor(i / stride) + .5), 0);
    last = { tick: frame.tick, heat: sum(heat), rate: sum(burned), center: moment / sum(heat) };
    if (frame.tick === burner.lastFeed) {
      cutoff = last;
      assert(sum(burned.subarray(guideRow * stride)) < .01 * cutoff.rate);
      assert(sum(heat.subarray(guideRow * stride)) > .4 * cutoff.heat);
    }
  }
  assert.equal(last.tick, burner.steps);
  assert(last.rate < .01 * cutoff.rate);
  assert(last.heat > .7 * cutoff.heat && last.heat < .8 * cutoff.heat);
  assert(last.center > cutoff.center + 25);
});

test('the three close-ups center the same cells with legible, distinct scales', () => {
  for (const [axis, extent] of [['x', 'width'], ['y', 'height']]) {
    assert(closeUp[axis] >= 0 && closeUp[axis] + closeUp[extent] <= burner[extent]);
    assert.equal(2 * (fuelPatch[axis] - closeUp[axis]) + fuelPatch.size, closeUp[extent]);
  }
  const palettes = [fuelColor, heatColor, burnColor];
  assert.equal(new Set(palettes.map(color => color(.25).join())).size, 3);
  for (const color of palettes) {
    assert.deepEqual(color(0), [12, 28, 35]);
    for (let i = 0; i <= 255; ++i) {
      const rgb = color(i / 255);
      assert.equal(rgb.length, 3);
      assert(rgb.every(v => Number.isInteger(v) && v >= 0 && v <= 255));
    }
  }
});
