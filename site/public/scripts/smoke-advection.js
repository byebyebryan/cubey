import { advectionTimelines, cellStyle, columns, directionLabel, gridPointStyle, target } from './advection-grid.js';

const frameLabel = (mode, frame, index, count) => {
  if (mode === 'tracer') {
    return index === 0
      ? `Time ${frame.time} · probe starts`
      : `Time ${frame.time} · probe step ${index} of ${count - 1}`;
  }
  return index === 0
    ? `Time ${frame.time} · initial field`
    : `Time ${frame.time} · grid step ${index} of ${count - 1}`;
};

const diagramDirection = (cell) => {
  const direction = directionLabel(cell);
  return direction === 'right' ? 'near horizontal' : direction.replace(' and ', '-');
};

for (const timeline of document.querySelectorAll('[data-advection-timeline]')) {
  const mode = timeline.dataset.advectionTimeline;
  if (mode !== 'tracer' && mode !== 'transport') continue;
  const frames = advectionTimelines[mode];
  const controls = timeline.querySelector('[data-timeline-controls]');
  const range = controls?.querySelector('input[type="range"]');
  const play = controls?.querySelector('[data-timeline-play]');
  const frameText = timeline.querySelector('[data-timeline-frame]');
  const note = timeline.querySelector('[data-timeline-note]');
  const cells = timeline.querySelectorAll('[data-timeline-cell]');
  const marker = timeline.querySelector('[data-timeline-marker]');
  const markerArrow = timeline.querySelector('.advection-timeline__marker-arrow');
  const legs = timeline.querySelectorAll('[data-timeline-leg]');
  const currentCell = timeline.querySelector('[data-timeline-current-cell]');
  const currentDirection = timeline.querySelector('[data-timeline-current-direction]');
  const currentLabel = timeline.querySelector('[data-timeline-current-label]');
  const targetIndex = target.y * columns + target.x;
  const reduceMotion = matchMedia('(prefers-reduced-motion: reduce)');

  if (!Array.isArray(frames) || frames.length < 2 || !controls || !range || !play) continue;

  let selectedIndex = 0;
  let timer = null;
  let playing = false;

  function paint(element, properties) {
    if (!element) return;
    for (const [name, value] of Object.entries(properties)) {
      element.style.setProperty(name, String(value));
    }
  }

  function pause() {
    if (timer !== null) window.clearTimeout(timer);
    timer = null;
    playing = false;
    play.textContent = 'Play steps';
  }

  function updateNote(frame) {
    if (!note) return;
    if (mode === 'tracer') {
      note.textContent = `The probe’s local arrow points ${directionLabel(frame.sample)} at time ${frame.time}.`;
    } else {
      note.textContent = `At the outlined cell, the arrow points ${directionLabel(frame.field[targetIndex])} at time ${frame.time}.`;
    }
  }

  function render(index) {
    selectedIndex = Math.min(frames.length - 1, Math.max(0, index));
    const frame = frames[selectedIndex];
    cells.forEach((cell, cellIndex) => paint(cell, cellStyle(frame.field[cellIndex])));

    if (mode === 'tracer') {
      paint(marker, gridPointStyle(frame.position));
      paint(markerArrow, cellStyle(frame.sample));
      legs.forEach((leg) => {
        leg.hidden = Number(leg.dataset.timelineLeg) > selectedIndex;
      });
    }

    if (mode === 'transport') {
      const current = frame.field[targetIndex];
      paint(currentCell, cellStyle(current));
      if (currentDirection) currentDirection.textContent = diagramDirection(current);
      if (currentLabel) currentLabel.textContent = `At time ${frame.time}`;
    }

    const label = frameLabel(mode, frame, selectedIndex, frames.length);
    if (frameText) frameText.textContent = label;
    range.value = String(selectedIndex);
    range.setAttribute('aria-valuetext', label);
    updateNote(frame);
  }

  function advance() {
    if (!playing) return;
    if (selectedIndex >= frames.length - 1) {
      pause();
      return;
    }
    render(selectedIndex + 1);
    if (selectedIndex >= frames.length - 1) {
      pause();
      return;
    }
    timer = window.setTimeout(advance, 1100);
  }

  function start() {
    if (reduceMotion.matches) return;
    if (playing) {
      pause();
      return;
    }
    if (selectedIndex >= frames.length - 1) render(0);
    playing = true;
    play.textContent = 'Pause playback';
    timer = window.setTimeout(advance, 1100);
  }

  range.addEventListener('input', () => {
    pause();
    render(range.valueAsNumber);
  });
  play.addEventListener('click', start);
  window.addEventListener('pagehide', pause);
  document.addEventListener('visibilitychange', () => {
    if (document.hidden) pause();
  });
  const onMotionChange = () => {
    if (reduceMotion.matches) pause();
    play.hidden = reduceMotion.matches;
  };
  reduceMotion.addEventListener('change', onMotionChange);

  render(0);
  play.hidden = reduceMotion.matches;
  controls.hidden = false;
}
