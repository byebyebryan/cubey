for (const timeline of document.querySelectorAll('[data-spin-timeline]')) {
  const controls = timeline.querySelector('[data-step-controls]');
  const fallback = timeline.querySelector('[data-step-fallback]');
  const steps = Array.from(fallback.querySelectorAll('input'));
  const range = controls.querySelector('input[type="range"]');
  const readout = controls.querySelector('[data-step-readout]');
  const play = controls.querySelector('[data-step-play]');
  const last = steps.length - 1;
  let timer = null;

  function select(index) {
    steps[index].checked = true;
    range.value = String(index);
    readout.textContent = `Step ${index} of ${last}`;
    range.setAttribute('aria-valuetext', readout.textContent);
  }

  function pause() {
    window.clearInterval(timer);
    timer = null;
    play.textContent = 'Play steps';
  }

  play.addEventListener('click', () => {
    if (timer !== null) {
      pause();
      return;
    }
    if (range.valueAsNumber === last) select(0);
    play.textContent = 'Pause steps';
    timer = window.setInterval(() => {
      select(range.valueAsNumber + 1);
      if (range.valueAsNumber >= last) pause();
    }, 1100);
  });
  range.addEventListener('pointerdown', pause);
  range.addEventListener('input', () => {
    pause();
    select(range.valueAsNumber);
  });
  window.addEventListener('pagehide', pause);
  document.addEventListener('visibilitychange', () => {
    if (document.hidden) pause();
  });
  matchMedia('(prefers-reduced-motion: reduce)').addEventListener('change', pause);
  select(Math.max(0, steps.findIndex(step => step.checked)));
  fallback.hidden = true;
  controls.hidden = false;
}
