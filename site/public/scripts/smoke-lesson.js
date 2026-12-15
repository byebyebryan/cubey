import { startSequence } from './lesson-steps.js';
import './plume-film.js';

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
    function pause() {
      diagram.classList.remove('is-playing');
      animate.setAttribute('aria-pressed', 'false');
    }
    animate.addEventListener('click', () => {
      if (diagram.classList.contains('is-playing')) return pause();
      startSequence(pause);
      diagram.classList.add('is-playing');
      animate.setAttribute('aria-pressed', 'true');
    });
    animate.hidden = false;
  }
}

const contents = document.querySelector('.lesson-contents');
if (contents) {
  const links = [...contents.querySelectorAll('a[href^="#"]')];
  const chapters = links.map(link => document.getElementById(link.hash.slice(1)));
  let scheduled = false;
  function markChapter() {
    scheduled = false;
    const top = Math.min(140, innerHeight * .22);
    const active = chapters.findLastIndex(chapter => chapter.getBoundingClientRect().top <= top);
    links.forEach((link, i) => {
      if (i === active) link.setAttribute('aria-current', 'location');
      else link.removeAttribute('aria-current');
    });
  }
  function schedule() {
    if (!scheduled) {
      scheduled = true;
      requestAnimationFrame(markChapter);
    }
  }
  window.addEventListener('scroll', schedule, { passive: true });
  window.addEventListener('resize', schedule);
  markChapter();
}

// Firefox restores the scroll offset on reload but collapses open examples
// above it. Preserve their height for this history entry, including when a
// chapter link creates a new entry. Fresh visits still start collapsed.
const examples = [...document.querySelectorAll('.lesson-story details[id]')];
function rememberExamples() {
  const open = examples.filter(example => example.open).map(example => example.id);
  if (open.length || history.state?.smokeExamples?.length) {
    history.replaceState({ ...history.state, smokeExamples: open }, '');
  }
}
for (const example of examples) {
  if (history.state?.smokeExamples?.includes(example.id)) example.open = true;
  example.addEventListener('toggle', rememberExamples);
}
window.addEventListener('hashchange', rememberExamples);

// Equations link to both <details> and <summary> anchors. A browser can
// scroll to either without opening it, including on a repeated visit.
function followFragment() {
  const target = document.getElementById(location.hash.slice(1));
  if (target?.matches('a[data-moved-study]')) {
    location.replace(target.href);
    return;
  }
  const disclosure = target?.closest('details');
  if (!disclosure) return;
  disclosure.open = true;
  const field = target.closest('[data-smoke-field]');
  if (field) document.querySelector(`[data-field-controls] [aria-controls="${field.id}"]`)?.click();
  target.scrollIntoView({ block: 'start' });
}
window.addEventListener('hashchange', followFragment);
for (const link of document.querySelectorAll('a[href^="#"]')) {
  link.addEventListener('click', () => { if (location.hash === link.hash) followFragment(); });
}
followFragment();
requestAnimationFrame(() => document.documentElement.setAttribute('data-lesson-ready', ''));
