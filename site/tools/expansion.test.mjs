import assert from 'node:assert/strict';
import test from 'node:test';
import { carryScalar, createGrid, project } from '../src/lib/buoyancy.ts';
import { expansionFrames, expansionPatch, pulse } from '../src/lib/expansion.ts';

const close = (a, b, tolerance = 1e-6) =>
  assert(Math.abs(a - b) < tolerance, `${a} differs from ${b}`);

function inspect({ width, height, stride, u, v, heat }, prior, rate) {
  let net = 0, requested = 0, sum = 0, moment = 0, minX = width, maxX = -1;
  for (let y = 0; y < height; ++y) {
    net += u[y * stride + width] - u[y * stride];
    for (let x = 0; x < width; ++x) {
      const i = x + y * stride;
      const q = heat[i];
      assert(q >= -1e-8 && q <= 1.000001);
      if (q > .25) {
        minX = Math.min(x, minX);
        maxX = Math.max(x, maxX);
        assert(y > 0 && y < height - 1 && x > 0 && x < width - 1);
      }
      sum += q;
      moment += (y + .5) * q;
      const target = rate * prior[i];
      requested += target;
      close(u[i + 1] - u[i] + v[i + stride] - v[i], target);
    }
  }
  for (let x = 0; x < width; ++x) net += v[x + height * stride] - v[x];
  close(net, requested, 1e-4);
  return { net, width: maxX - minX + 1, center: moment / sum, sum };
}

test('the center splits four equal ways and the next cell passes one share onward', () => {
  const { grid, target } = expansionPatch();
  const { u, v, stride: s } = grid;
  assert.equal(target.filter(Boolean).length, 1);
  const c = s + 1, right = c + 1;
  for (const flow of [-u[c], u[right], -v[c], v[c + s]]) close(flow, .1);
  close(u[right + 1], .05);
  close(-v[right], .025);
  close(v[right + s], .025);
  close(inspect(grid, target, 1).net, .4);

  // Removing the source removes this pure expansion, with no lift here.
  project(grid, new Float64Array(target.length));
  assert(u.every(speed => Math.abs(speed) < 1e-6));
  assert(v.every(speed => Math.abs(speed) < 1e-6));
});

test('the warm gas marker fills added volume, leaves at outlets and admits only unmarked ambient air', () => {
  const g = createGrid(5, 3, 1, 1.5);
  g.heat.fill(1);
  project(g, g.heat.map(() => .1));
  const full = carryScalar(g, g.heat, 'open-marker');
  assert(full.every(q => Math.abs(1 - q) < 1e-6));

  g.u.fill(.3);
  g.v.fill(0);
  const translated = carryScalar(g, g.heat, 'open-marker');
  for (let y = 0; y < g.height; ++y) {
    const row = translated.subarray(y * g.stride, y * g.stride + g.width);
    assert(row[0] < 1 && row[0] > 0);
    close(row.at(-1), 1);
    close(row.reduce((a, b) => a + b, 0), g.width - .3);
  }
});

test('only the spreading arm asks for extra outflow and only during the pulse', () => {
  let last, during, after;
  for (const { tick, rising, spreading } of expansionFrames()) {
    assert.equal(tick, last ? last.tick + 1 : 0);
    if (!tick) assert.deepEqual(rising, spreading);
    const rate = tick > 0 && tick <= pulse.duration ? pulse.rate : 0;
    const a = inspect(rising, rising.heat, 0);
    const b = inspect(spreading, last?.tag ?? spreading.heat, rate);
    if (rate) assert(b.net > 0);
    const nearBottom = 18 * spreading.stride + pulse.width / 2;
    last = { tick, tag: spreading.heat, a, b, bottom: spreading.v[nearBottom] };
    if (tick === pulse.duration) during = last;
    if (tick === pulse.duration + 1) after = last;
  }
  assert.equal(last.tick, pulse.steps);
  assert(during.b.width > 1.8 * during.a.width);
  assert(during.bottom < 0 && after.bottom > 0);
  assert(last.a.center > pulse.centerY + 25 && last.b.center > pulse.centerY + 25);
  close(last.b.sum, during.b.sum, .02);
  close(last.a.sum, during.a.sum, .02);
});
