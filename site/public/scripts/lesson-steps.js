// Claim playback on the reader's click, even if a film is still loading.
// Starting a diagram can then cancel a pending play as well as a live one.
let stopSequence;
let activeFilm;
export function startSequence(pause, film) {
  stopSequence?.();
  stopSequence = pause;
  activeFilm = film;
  for (const video of document.querySelectorAll('video')) {
    if (video !== film) video.pause();
  }
}
document.addEventListener('play', event => {
  const video = event.target;
  if (video !== activeFilm && !video.paused && !video.hasAttribute('data-hover-clip')) stopSequence?.();
}, true);
window.addEventListener('pagehide', () => stopSequence?.());
document.addEventListener('visibilitychange', () => { if (document.hidden) stopSequence?.(); });
matchMedia('(prefers-reduced-motion: reduce)').addEventListener('change', () => stopSequence?.());

for (const timeline of document.querySelectorAll('[data-lesson-timeline]')) {
  const controls = timeline.querySelector('[data-step-controls]');
  const fallback = timeline.querySelector('[data-step-fallback]');
  const steps = [...fallback.querySelectorAll('input')];
  const range = controls.querySelector('input[type="range"]');
  const readout = controls.querySelector('[data-step-readout]');
  const play = controls.querySelector('[data-step-play]');
  const ticks = [...controls.querySelectorAll('.step-ticks button')];
  const label = play.textContent;
  const unit = controls.dataset.unit === 'stage' ? 'Stage' : 'Step';
  const last = steps.length - 1;
  let timer;

  function select(index) {
    steps[index].checked = true;
    range.value = String(index);
    const title = ticks[index]?.textContent ?? `${unit} ${index} of ${last}`;
    if (readout) readout.textContent = title;
    range.setAttribute('aria-valuetext', title);
    ticks.forEach((tick, i) => tick.setAttribute('aria-pressed', String(i === index)));
  }

  function pause() {
    window.clearInterval(timer);
    timer = undefined;
    play.textContent = label;
  }

  play.addEventListener('click', () => {
    if (timer !== undefined) return pause();
    startSequence(pause);
    if (range.valueAsNumber === last) select(0);
    play.textContent = 'Pause';
    timer = window.setInterval(() => {
      select(range.valueAsNumber + 1);
      if (range.valueAsNumber >= last) pause();
    }, Number(controls.dataset.interval));
  });
  ticks.forEach((button, i) => button.addEventListener('click', () => { pause(); select(i); }));
  range.addEventListener('pointerdown', pause);
  range.addEventListener('input', () => { pause(); select(range.valueAsNumber); });
  select(Math.max(0, steps.findIndex(step => step.checked)));
  fallback.hidden = true;
  controls.hidden = false;
}
