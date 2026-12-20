import assert from 'node:assert/strict';
import { createHash } from 'node:crypto';
import { readFileSync } from 'node:fs';
import test from 'node:test';
import { balance, cellScene, net } from '../public/scripts/six-faces.js';

const load = path => JSON.parse(readFileSync(new URL(path, import.meta.url), 'utf8'));
const { source, recordings, delivery, samples } = load('../media/receipts/gas-scenes.json');
const media = load('../media/manifest.json');
const assets = new Map(media.assets.map(a => [a.id, a]));
const sha = input => createHash('sha256').update(input).digest('hex');
const option = (key, flag) => {
  const args = recordings[key].arguments;
  assert.ok(args.includes(flag), key + ' lacks ' + flag);
  return args[args.indexOf(flag) + 1];
};

test('gas film deliveries retain their ordered native inputs and exact frame counts', () => {
  const files = Object.fromEntries(Object.entries(source.projectFiles).sort(([a], [b]) => a < b ? -1 : 1));
  assert.equal(sha(JSON.stringify(files)), source.projectSha256);
  const hashes = new Map([...Object.values(recordings), ...Object.values(delivery)].map(r => [r.output || r.file, r.sha256]));
  for (const [id, item] of Object.entries(delivery)) {
    const a = assets.get(id);
    assert.equal(a.sha256, item.sha256, id);
    assert.equal(a.bytes, item.bytes, id);
    assert.equal(a.provenance.sourceRevision, 'sha256:' + source.projectSha256);
    const inputs = item.inputs.map(key => hashes.get(key));
    assert.ok(inputs.every(Boolean));
    assert.equal(a.provenance.sourceSha256, inputs.length === 1 ? inputs[0] : sha(inputs.join('')));
    if (a.kind === 'video') {
      for (const path of item.inputs) {
        const key = path.replace('.mp4', '');
        assert.equal(item.frames, Number(option(key, '--frames')));
        assert.equal(item.fps, key === 'plumes' ? '24/1' : option(key, '--fps') + '/1');
        assert.equal(recordings[key].sha256, hashes.get(path));
      }
    }
  }
  for (const id of ['smoke-3d', 'fire-2d', 'explosion-2d']) {
    assert.ok(delivery[media.selections[id].film]);
    assert.ok(delivery[media.selections[id].poster]);
    const film = assets.get(media.selections[id].film);
    const key = delivery[film.id].inputs[0].replace('.mp4', '');
    assert.equal(option(key, '--width'), '1920');
    assert.equal(option(key, '--height'), '1080');
    assert.equal(option(key, '--fps'), '30');
    assert.equal(film.width, 1280);
    assert.equal(film.height, 720);
    assert.ok(Object.keys(source.compiledShaders[recordings[key].app]).length >= 8);
  }
});

test('the burner compares the same stored state across three views after cutoff', () => {
  assert.deepEqual(delivery['fire-2d-fields-film'].inputs, ['fuel.mp4','heat.mp4','burn.mp4']);
  for (const view of ['fuel', 'heat', 'burn']) {
    assert.equal(option(view, '--pre-roll'), '164');
    assert.equal(option(view, '--cutoff'), '200');
    assert.equal(option(view, '--debug-view'), view);
    assert.equal(recordings[view].lastTick, 255);
    assert.equal(recordings[view].rawFields['grid-240.f32'], recordings.fuel.rawFields['grid-240.f32']);
  }
  assert.ok(recordings.fuel.rawFields['grid-240.f32']);
  assert.ok(samples.burner.peakBurn240 < samples.burner.peakBurn200 / 4);
  assert.ok(samples.burner.peakHeat240 > 0.2);
});

test('the expanding patch starts with the same material and releases the target at step 21', () => {
  assert.deepEqual(delivery['explosion-2d-fields-film'].inputs, ['lift.mp4','pulse.mp4']);
  assert.equal(recordings.lift.binarySha256, recordings.pulse.binarySha256);
  const normalize = key => recordings[key].arguments.filter(s => s !== '--no-expansion')
    .map(s => s === key ? 'fields' : s === key + '.mp4' ? 'recording' : s);
  assert.deepEqual(normalize('pulse'), normalize('lift'));
  assert.ok(recordings.lift.arguments.includes('--no-expansion') && !recordings.pulse.arguments.includes('--no-expansion'));
  const {initialMaterialIdentical, lift, pulse, tick20, tick21} = samples.expansion;
  assert.ok(initialMaterialIdentical);
  assert.ok(lift.requested === 0 && pulse.requested > 0 && pulse.minV < lift.minV);
  assert.ok(tick20.requested > 0 && tick21.requested === 0 && tick21.maxV > 0);
  for (const frame of [lift, pulse, tick20, tick21]) {
    assert.ok(Math.abs(frame.requested - frame.boundary) < .01 && frame.maxError < 2e-5);
  }
});

test('both smoke inspections hold the exact shaded film state and cross from cyan to amber', () => {
  const ray = samples.ray;
  const first = Number(option('plumes','--pre-roll')) + 1;
  assert.equal(first + delivery['smoke-3d-bowed-plumes'].frame, ray.tick);
  for (const key of ['orbit','layers']) {
    assert.ok(recordings[key].arguments.includes('--freeze'));
    assert.equal(recordings[key].lastTick, ray.tick);
    for (const field of ['velocity','tentative','dye','light']) {
      const name = `${field}-${ray.tick}.f16`;
      assert.ok(recordings.plumes.rawFields[name]);
      assert.equal(recordings[key].rawFields[name], recordings.plumes.rawFields[name]);
    }
  }
  assert.equal(ray.amberCyan.length, delivery['smoke-3d-layers-film'].frames);
  assert.equal(ray.firstDepth + (ray.amberCyan.length - 1) * ray.step, -20);
  assert.ok(ray.shadedRGB[2] > ray.shadedRGB[0] && ray.nearRGB[2] > ray.nearRGB[0] && ray.farRGB[0] > ray.farRGB[2]);
  assert.ok(ray.amberCyan[0][1] > 5 * ray.amberCyan[0][0]);
  assert.ok(ray.amberCyan.at(-1)[0] > 5 * ray.amberCyan.at(-1)[1]);
});

test('the six-face reading uses each signed contribution once and verifies a second, unforced example', () => {
  const {steps, control, order} = samples.faces;
  assert.deepEqual(order, ['left','right','bottom','top','back','front']);
  assert.equal(steps.length, 9);
  assert.equal(option('control','--twist'), '0');
  assert.equal(option('control','--depth-offset'), '0');
  assert.ok(control.tick > 3.93 * 30);
  for (const s of [...steps, control]) {
    assert.equal(s.after.length, 6);
    const {sides, depth, residual} = balance(s.after);
    assert.ok(sides > 0 && depth < 0 && Math.max(sides,-depth) <= 1.5);
    assert.equal(residual, net(s.after));
    assert.ok(Math.abs(residual) < Math.min(Math.abs(net(s.before)), sides * .28));
    assert.ok(s.screen.every(x => x > 0 && x < 1));
  }
  for (const s of [steps[4],control]) {
    assert.ok(s.after.slice(0,4).every(x => x > 0) && s.after.slice(4).every(x => x < 0));
    assert.ok(Math.abs(net(s.after)) < 0.025);
  }
  assert.ok(steps[0].after[0] < 0 && steps.at(-1).after[2] < 0);
  for (const [i, s] of steps.entries()) {
    assert.equal(s.tick, 114 + i);
    assert.equal(delivery['smoke-3d-step-' + s.tick].frame, s.tick - 28);
    const flat = cellScene(0, s.after);
    const cube = cellScene(100, s.after);
    assert.equal((flat.match(/paint-order="stroke fill" stroke-linejoin/g) ?? []).length, 4);
    assert.equal((cube.match(/paint-order="stroke fill" stroke-linejoin/g) ?? []).length, 6);
    assert.doesNotMatch(flat, /Front|Back/);
    assert.match(cube, /Back.*Front/);
    for (const t of [0,35,50,75,100]) assert.doesNotMatch(cellScene(t, s.after), /Infinity|undefined|NaN/);
  }
});
