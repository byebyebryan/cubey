import { fieldPlayback } from './field-playback.js';

// The same samples and speed scale apply to every frame. Keep a small
// arrowhead on slower return flow. A zero vector draws nothing.
function arrowPaths(frame, spacing, width) {
  const columns = width / spacing;
  const paths = ['', '', ''];
  for (let n = 0; n < frame.length / 2; ++n) {
    const u = frame[2 * n], v = -frame[2 * n + 1];
    const speed = Math.hypot(u, v);
    if (speed < 1) continue;
    const x = (n % columns + .5) * spacing;
    const y = (Math.floor(n / columns) + .5) * spacing;
    const dx = u / speed, dy = v / speed;
    const half = Math.min(spacing * .45, .95 + 4.05 * Math.sqrt(speed / 110));
    const head = Math.min(2.1, half * .78);
    const point = (along, across = 0) =>
      (x + dx * along - dy * across).toFixed(2) + ' ' + (y + dy * along + dx * across).toFixed(2);
    const band = speed < 12 ? 0 : speed < 35 ? 1 : 2;
    paths[band] += `M${point(-half)}L${point(half)}M${point(half - head, head * .65)}L${point(half)}L${point(half - head, -head * .65)}`;
  }
  return paths;
}

for (const study of document.querySelectorAll('[data-buoyancy], [data-expansion]')) {
  const overlay = study.querySelector('[data-show-vectors]');
  const toggle = overlay.querySelector('input');
  const panels = Array.from(study.querySelectorAll('[data-vectors]'), group => ({
    frames: JSON.parse(group.dataset.vectors),
    bands: Array.from(group.children, band => band.querySelectorAll('path')),
    width: group.ownerSVGElement.viewBox.baseVal.width,
  }));
  const spacing = Number(study.dataset.spacing);

  const player = fieldPlayback(study, (_, frame) => {
    for (const { frames, bands, width } of panels) {
      const arrows = toggle.checked ? arrowPaths(frames[frame], spacing, width) : [];
      bands.forEach((paths, i) => {
        for (const path of paths) path.setAttribute('d', arrows[i] ?? '');
      });
    }
  });
  toggle.addEventListener('change', player.refresh);
  for (const cue of document.querySelectorAll(`[data-return-flow][aria-controls="${study.id}"]`)) {
    cue.addEventListener('click', () => {
      toggle.checked = true;
      player.seek(Number(cue.dataset.returnFlow), { jump: !study.contains(cue) });
    });
    cue.hidden = false;
  }
  study.querySelector('[data-cues]')?.removeAttribute('hidden');
  overlay.hidden = false;
}

document.documentElement.setAttribute('data-lesson-ready', '');
