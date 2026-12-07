import assert from 'node:assert/strict';
import test from 'node:test';
import { columns, faces, frames, panelView, rows } from '../public/scripts/pressure-grid.js';

test('projection balances every cell without opening the grid walls', () => {
  for (const { after, divBefore, divAfter } of frames) {
    assert(Math.max(...divBefore.map(Math.abs)) > .1);
    assert(Math.max(...divAfter.map(Math.abs)) < 1e-8);
    for (let y = 0; y < rows; y++) {
      assert.equal(after.u[y * (columns + 1)], 0);
      assert.equal(after.u[y * (columns + 1) + columns], 0);
    }
    for (let x = 0; x < columns; x++) {
      assert.equal(after.v[x], 0);
      assert.equal(after.v[rows * columns + x], 0);
    }
  }
});

test('the shared edge responds to the pressure difference between its two cells', () => {
  const { index, from, to } = faces.find(face => face.marked);
  const { before, pressure, correction, after } = frames[0];
  assert(before.v[index] < 0);
  assert(pressure[from] > pressure[to]);
  assert.equal(correction.v[index], pressure[from] - pressure[to]);
  assert(after.v[index] > before.v[index] && after.v[index] < 0);
  assert(after.u.some(speed => Math.abs(speed) > .1));
});

test('pressure colors distinguish the outlined cells while the correction shows its direction', () => {
  const { from, to } = faces.find(face => face.marked);
  const first = panelView(frames[0], 'correction');
  const fourth = panelView(frames[3], 'correction');
  assert.equal(first.colors.length, columns * rows);
  assert.notEqual(first.colors[from], first.colors[to]);
  assert.deepEqual(first.labels, []);
  assert.equal(first.edge, 'points down');
  assert.equal(fourth.edge, 'points up');
});

test('faster arrows remain prominent as weaker motion fills the grid', () => {
  const { arrows } = panelView(frames[3], 'before');
  const nearby = arrows.filter((_, index) => !faces[index].marked);
  const visible = nearby.filter(arrow => arrow.opacity > 0).sort((a, b) => a.length - b.length);
  const weakest = visible[0];
  const strongest = visible.at(-1);
  assert(nearby.some(arrow => arrow.opacity === 0));
  assert(weakest.opacity >= .34 && weakest.opacity < .45 && strongest.opacity > .7);
  assert(weakest.length >= .085 * 100 / columns);
  assert(weakest.weight < strongest.weight);
  assert.equal(arrows[faces.findIndex(face => face.marked)].opacity, 1);
});

test('later steps carry the corrected flow onward after the push stops', () => {
  assert.deepEqual(frames.map(frame => frame.push > 0), [true, true, true, false, false]);
  assert(frames[4].after.v.some(speed => Math.abs(speed) > .1));
  assert.notDeepEqual(frames[3].after.v, frames[4].after.v);
});
