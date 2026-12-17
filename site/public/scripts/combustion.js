import { fieldPlayback } from './field-playback.js';

const study = document.querySelector('[data-combustion]');
const cutoff = Number(study.dataset.cutoff);
const feed = study.querySelector('[data-feed]');
const fields = study.querySelector('[data-readings]');
const readings = JSON.parse(fields.dataset.readings);
const states = JSON.parse(fields.dataset.states);
const labels = study.querySelectorAll('[data-reading]');
const player = fieldPlayback(study, (tick, frame) => {
  const status = tick === 0 ? 'Before fuel' : tick < cutoff ? 'Adding fuel' :
    tick === cutoff ? 'Last fuel added' : 'Supply off';
  feed.textContent = status;
  feed.toggleAttribute('data-on', tick > 0 && tick <= cutoff);
  const row = readings[states[frame]];
  labels.forEach((label, i) => {
    if (label.textContent !== row[i]) label.textContent = row[i];
  });
  return status + '. In the marked patch, ' + row.join(', ').toLowerCase() + '.';
});

labels.forEach(label => { label.hidden = false; });
study.querySelector('[data-static-note]').hidden = true;
study.querySelector('[data-replay]').addEventListener('click', () => player.seek(0, { replay: true }));
study.querySelector('[data-cut]').addEventListener('click', () => player.seek(cutoff));
study.querySelector('[data-fire-cues]').hidden = false;
const compare = document.querySelector('[data-compare-at]');
compare.addEventListener('click', () =>
  player.seek(Number(compare.dataset.compareAt), { replay: true, until: cutoff, delay: 260, jump: true }));
compare.hidden = false;
const replay = document.querySelector('[data-watch-cut]');
replay.addEventListener('click', () => player.seek(cutoff, { replay: true, jump: true }));
replay.hidden = false;
document.documentElement.setAttribute('data-lesson-ready', '');
