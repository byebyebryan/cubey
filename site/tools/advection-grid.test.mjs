import assert from 'node:assert/strict';
import test from 'node:test';
import { advectionTimelines, advectionUpdate, columns, rows, target } from '../public/scripts/advection-grid.js';

const { tracer, transport } = advectionTimelines;
const targetIndex = target.y * columns + target.x;
const closeTo = (actual, expected) => assert(Math.abs(actual - expected) < 1e-9, `${actual} ≈ ${expected}`);
const dyeCenterX = field => field.reduce((sum, { dye }, index) => sum + dye * (index % columns), 0)
  / field.reduce((sum, { dye }) => sum + dye, 0);

test('the held velocity field bends the tracer and carries dye without changing its arrows', () => {
  assert.equal(tracer.length, 4);
  assert.equal(transport.length, tracer.length);
  assert.equal(tracer[0].field, transport[0].field);
  tracer.slice(1).forEach(({ position, time, field }, index) => {
    const from = tracer[index];
    assert.equal(time, index + 1);
    closeTo(position.x - from.position.x, from.sample.u);
    closeTo(position.y - from.position.y, from.sample.v);
    for (const [cellIndex, { u, v }] of field.entries()) {
      closeTo(u, tracer[0].field[cellIndex].u);
      closeTo(v, tracer[0].field[cellIndex].v);
    }
    assert(dyeCenterX(field) > dyeCenterX(from.field) + 0.5);
  });
  assert(tracer[0].sample.v < tracer[1].sample.v && tracer[2].sample.v > 0);
  assert(tracer[3].field[targetIndex].dye > tracer[0].field[targetIndex].dye + 0.25);
});

test('self-advection shifts the tilt pattern through the entire visible crop', () => {
  for (const { time, field } of transport) {
    assert.equal(field.length, rows * columns);
    field.forEach(({ u, v }, index) => {
      closeTo(u, 0.85);
      closeTo(v, 0.35 * (index % columns - 3.2 - time * 0.85));
    });
  }

  const initial = transport[0].field[targetIndex];
  const final = transport[3].field[targetIndex];
  assert(initial.v > 0 && final.v < 0);
  assert(final.dye > initial.dye + 0.35);
});

test('the one-step lookup traces from the destination and blends four old samples', () => {
  const { previous, next, departure, donors } = advectionUpdate;
  assert.equal(previous, transport[2]);
  assert.equal(next, transport[3]);
  closeTo(departure.x, target.x - previous.field[targetIndex].u);
  closeTo(departure.y, target.y - previous.field[targetIndex].v);
  closeTo(departure.x, 3.15);
  closeTo(departure.y, 2.315);
  assert.deepEqual(donors, [17, 18, 24, 25]);
  const wx = departure.x % 1;
  const wy = departure.y % 1;
  const weights = [(1 - wx) * (1 - wy), wx * (1 - wy), (1 - wx) * wy, wx * wy];
  for (const key of ['dye', 'u', 'v']) {
    const blend = donors.reduce((total, cell, index) => total + previous.field[cell][key] * weights[index], 0);
    closeTo(next.field[targetIndex][key], blend);
  }
});
