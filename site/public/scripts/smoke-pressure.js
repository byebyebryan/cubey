import { frames, panelView } from './pressure-grid.js';

for (const study of document.querySelectorAll('[data-pressure-study]')) {
  const controls = study.querySelector('[data-field-controls]');
  const fields = Array.from(study.querySelectorAll('[data-smoke-field]'));
  const buttons = Array.from(controls?.querySelectorAll('button') ?? []);
  if (controls && fields.length > 0 && fields.length === buttons.length) {
    const showField = (index) => {
      fields.forEach((field, i) => { field.hidden = i !== index; });
      buttons.forEach((button, i) => button.setAttribute('aria-pressed', String(i === index)));
    };
    buttons.forEach((button, index) => button.addEventListener('click', () => showField(index)));
    showField(0);
    controls.hidden = false;
    study.setAttribute('data-enhanced', '');
  }

  const diagram = study.querySelector('[data-cell-diagram]');
  const animate = diagram?.querySelector('[data-animate-cells]');
  if (diagram && animate) {
    animate.addEventListener('click', () => {
      const playing = diagram.classList.toggle('is-playing');
      animate.setAttribute('aria-pressed', String(playing));
    });
    animate.hidden = false;
  }

}

for (const grid of document.querySelectorAll('[data-pressure-grid]')) {
  const controls = grid.querySelector('[data-grid-controls]');
  const slider = grid.querySelector('input[type=range]');
  const play = grid.querySelector('[data-grid-play]');
  const tick = grid.querySelector('[data-grid-tick]');
  const push = grid.querySelector('[data-grid-push]');
  const reduceMotion = matchMedia('(prefers-reduced-motion: reduce)');
  const panels = Array.from(grid.querySelectorAll('[data-grid-panel]'), panel => ({
    id: panel.dataset.gridPanel,
    cells: Array.from(panel.querySelectorAll('.pressure-grid-cell'), cell => ({
      cell, value: cell.querySelector('[data-grid-cell-value]'),
    })),
    arrows: panel.querySelectorAll('.pressure-grid-arrow'),
    edge: panel.querySelector('[data-grid-edge]'),
  }));
  let current = 0;
  let timer;

  const pause = () => {
    clearInterval(timer);
    timer = undefined;
    play.textContent = 'Play steps';
  };

  const show = (index) => {
    current = index;
    const frame = frames[index];
    slider.value = String(index + 1);
    const step = `Step ${index + 1} of ${frames.length}`;
    const source = frame.push ? 'Upward push on' : 'Push off · flow continues';
    slider.setAttribute('aria-valuetext', `${step}. ${source}`);
    tick.textContent = step;
    push.textContent = source;
    for (const panel of panels) {
      const view = panelView(frame, panel.id);
      panel.cells.forEach(({ cell, value }, i) => {
        cell.style.background = view.colors[i];
        if (value) value.textContent = view.labels[i];
      });
      panel.arrows.forEach((arrow, i) => {
        const vector = view.arrows[i];
        arrow.style.setProperty('--length', `${vector.length}%`);
        arrow.style.setProperty('--direction', `${vector.direction}deg`);
        arrow.style.setProperty('--weight', String(vector.weight));
        arrow.style.opacity = String(vector.opacity);
      });
      panel.edge.textContent = view.edge;
    }
  };

  slider.addEventListener('input', () => {
    pause();
    show(slider.valueAsNumber - 1);
  });
  play.addEventListener('click', () => {
    if (timer !== undefined) {
      pause();
      return;
    }
    if (current === frames.length - 1) show(0);
    play.textContent = 'Pause';
    timer = setInterval(() => {
      show(current + 1);
      if (current === frames.length - 1) pause();
    }, 1100);
  });
  reduceMotion.addEventListener('change', () => { if (reduceMotion.matches) pause(); });
  window.addEventListener('pagehide', pause);
  document.addEventListener('visibilitychange', () => { if (document.hidden) pause(); });
  show(0);
  controls.hidden = false;
}
