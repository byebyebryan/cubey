import { startSequence } from './lesson-steps.js';
import { balance, cellScene, flowLabel, net } from './six-faces.js';

const study = document.querySelector('[data-depth-study]');
const get = id => study.querySelector('#' + id);
const frames = JSON.parse(study.dataset.steps);
const start = Number(study.dataset.start);
const limit = Number(study.dataset.limit);
const view = get('view');
const step = get('step');
const turn = get('rotate');
const play = get('play-steps');
const grid = get('face-grid');
const reduce = matchMedia('(prefers-reduced-motion: reduce)');
const values = ['before', 'after'].map(k => [...study.querySelectorAll('[data-' + k + ']')]);
let atStart = true;
let timer, rotation;

function show() {
  const angle = view.valueAsNumber;
  const showDepth = angle >= 65;
  const index = step.valueAsNumber;
  const frame = frames[index];
  const {sides, depth, residual} = balance(frame.after);
  get('view-title').textContent = angle === 0 ? 'One flat slice' : angle === 100 ? 'All six faces' : 'Turning the grid';
  grid.innerHTML = cellScene(angle, frame.after);
  const description = `Four sides, ${flowLabel(sides)}. ` +
    (showDepth ? `Front and back, ${flowLabel(depth)}.` : 'Two faces are hidden.');
  grid.setAttribute('aria-label', description + ' Net flow in cell volumes per step.');
  get('location').src = frame.image;
  get('locator').style.left = frame.screen[0] * 100 + '%';
  get('locator').style.top = frame.screen[1] * 100 + '%';
  get('moment').textContent = `Step ${frame.tick} · ${frame.seconds.toFixed(2)} s`;
  get('step-title').textContent = `step ${frame.tick}`;
  get('count').textContent = `${index + 1} / ${frames.length}`;
  get('side-value').textContent = flowLabel(sides);
  get('depth-value').textContent = showDepth ? flowLabel(depth) : 'Hidden';
  get('side-bar').style.width = Math.abs(sides) / limit * 100 + '%';
  get('depth-bar').style.width = (showDepth ? Math.abs(depth) / limit * 100 : 0) + '%';
  const enteringBoth = frame.after[4] < 0 && frame.after[5] < 0;
  get('finding').textContent = !showDepth ? 'Two faces are hidden'
    : enteringBoth ? 'Air enters through both faces' : 'Air enters through the back';
  get('explain').textContent = showDepth
    ? (enteringBoth ? 'Together they nearly balance the outflow through the sides. ' :
        'Some leaves through the front. The rest nearly balances the sides. ') +
      `The difference is ${Math.abs(residual).toFixed(3)} cell volumes per step.`
    : 'Turn the grid to see the neighbors in front of this layer and behind it. The flow stays frozen as you turn.';
  get('raw').textContent = flowLabel(net(frame.before), 4);
  get('corrected').textContent = flowLabel(residual, 4);
  [frame.before, frame.after].forEach((samples, i) => {
    values[i].forEach((td, j) => td.textContent = flowLabel(samples[j] ?? net(samples), 4));
  });
  view.setAttribute('aria-valuetext', angle === 0 ? 'Flat slice' : angle === 100 ? '3D view' : angle + '% turned');
  step.setAttribute('aria-valuetext', `Step ${index + 1} of ${frames.length}. ${description}`);
  turn.textContent = rotation ? 'Pause turn' : showDepth ? 'Flatten' : 'Turn the grid';
  play.textContent = timer ? 'Pause' : index === frames.length - 1 ? 'Replay steps' : 'Play steps';
}

function stop() {
  clearTimeout(timer);
  cancelAnimationFrame(rotation);
  timer = rotation = undefined;
  show();
}

turn.addEventListener('click', () => {
  if (rotation) return stop();
  startSequence(stop);
  const from = view.valueAsNumber;
  const to = from >= 65 ? 0 : 100;
  if (reduce.matches) {
    view.value = to;
    show();
    return;
  }
  const begin = performance.now();
  function rotate(now) {
    const t = Math.max(0, Math.min(1, (now - begin) / 1200));
    view.value = from + (to - from) * t * t * (3 - 2 * t);
    // The range can round to its endpoint just before the easing ends.
    rotation = view.valueAsNumber === to ? undefined : requestAnimationFrame(rotate);
    show();
  }
  rotation = requestAnimationFrame(rotate);
});
view.addEventListener('input', stop);
step.addEventListener('input', () => {
  atStart = false;
  view.value = 100;
  stop();
});
for (const range of [view, step]) {
  range.addEventListener('pointerdown', stop);
  range.addEventListener('keydown', event => {
    if (event.key === 'Home' || event.key === 'End') stop();
  });
}
get('reset').addEventListener('click', () => {
  atStart = true;
  view.value = 0;
  step.value = start;
  stop();
});
play.addEventListener('click', () => {
  if (timer) return stop();
  startSequence(stop);
  view.value = 100;
  if (atStart || step.valueAsNumber === frames.length - 1) step.value = 0;
  atStart = false;
  function advance() {
    step.stepUp();
    timer = step.valueAsNumber < frames.length - 1 ? setTimeout(advance, 740) : undefined;
    show();
  }
  timer = setTimeout(advance, 740);
  show();
});

show();
study.querySelector('[data-depth-fallback]').hidden = true;
study.querySelector('[data-turn]').hidden = false;
get('balance').hidden = false;
