import { startSequence } from './lesson-steps.js';

// All panels use a single clock. No decoding, fetching or solver work
// between frames. Leave the radio stills usable until setup succeeds.
export function fieldPlayback(study, paint) {
  const controls = study.querySelector('[data-playback]');
  const stills = study.querySelector('[data-stills]');
  const range = controls.querySelector('input');
  const play = controls.querySelector('[data-play]');
  const readout = controls.querySelector('[data-tick]');
  const field = study.querySelector('.rise-pair');
  const side = Number(study.dataset.side);
  const last = Number(range.max);
  const step = Number(range.step);
  const interval = Number(study.dataset.interval ?? 75);
  let timer;

  function show(tick) {
    const frame = tick / step;
    const x = (frame % side) * 100 / (side - 1);
    const y = Math.floor(frame / side) * 100 / (side - 1);
    field.style.setProperty('--position', `${x}% ${y}%`);
    field.toggleAttribute('data-start', tick === 0);
    readout.textContent = String(tick);
    range.value = String(tick);
    const note = paint(tick, frame);
    range.setAttribute('aria-valuetext', `Step ${tick} of ${last}` + (note ? ', ' + note : ''));
  }

  function pause() {
    clearInterval(timer);
    timer = undefined;
    play.removeAttribute('data-playing');
    play.textContent = 'Play';
  }

  function run(tick, until = last, delay = interval) {
    startSequence(pause);
    show(tick === last ? 0 : tick);
    play.setAttribute('data-playing', '');
    play.textContent = 'Pause';
    timer = setInterval(() => {
      show(range.valueAsNumber + step);
      if (range.valueAsNumber >= until) pause();
    }, delay);
  }

  play.addEventListener('click', () => timer === undefined ? run(range.valueAsNumber) : pause());
  range.addEventListener('pointerdown', pause);
  range.addEventListener('input', () => { pause(); show(range.valueAsNumber); });
  show(Number(stills.querySelector(':checked').value));
  stills.hidden = true;
  controls.hidden = false;

  return {
    refresh() { show(range.valueAsNumber); },
    seek(tick, { replay = false, jump = false, until = last, delay = interval } = {}) {
      if (replay) run(tick, until, delay);
      else { startSequence(pause); show(tick); }
      if (jump) {
        range.focus({ preventScroll: true });
        study.scrollIntoView({ block: 'center' });
      }
    },
  };
}
