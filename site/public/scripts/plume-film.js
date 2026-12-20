import { startSequence } from './lesson-steps.js';

// The posters are real frames. Keep them in place until the reader asks
// for playback or a seek, even when the comparison is already in view.
for (const figure of document.querySelectorAll('[data-plume-film]')) {
  if (location.protocol === 'file:' || !window.fetch || !URL.createObjectURL) continue;
  const video = figure.querySelector('video');
  const controls = figure.querySelector('[data-film-controls]');
  const status = figure.querySelector('.film-loading');
  const play = controls.querySelector('[data-film-play]');
  const range = controls.querySelector('input');
  const readout = controls.querySelector('[data-film-time]');
  const cues = [...controls.querySelectorAll('[data-seek]')];
  const labels = figure.dataset.frameLabels ? JSON.parse(figure.dataset.frameLabels) : null;
  const sample = controls.querySelector('[data-sample]');
  const dye = figure.dataset.dye ? JSON.parse(figure.dataset.dye) : null;
  const pulse = controls.querySelector('.source-status');
  const sources = [...video.querySelectorAll('source')];
  const mobile = sources[0].media && matchMedia(sources[0].media);
  const fps = Number(figure.dataset.fps);
  const last = Number(range.max);
  let frame = range.valueAsNumber;
  let objectURL;
  let loading;
  let playAfterLoad = false;
  let paintId;

  function smooth(x) {
    return x <= 0 ? 0 : x >= 1 ? 1 : x * x * (3 - 2 * x);
  }

  function showPulse() {
    const { rise, fade, stop } = pulse.dataset;
    // The first frame already includes one scene update. This is the
    // prescribed input envelope, independent of the measured arrow lengths.
    const time = (frame + 1) / fps;
    const strength = smooth(time / rise) * (1 - smooth((time - fade) / (stop - fade)));
    pulse.querySelector('i').style.width = strength * 100 + '%';
    pulse.classList.toggle('off', strength === 0);
    pulse.querySelector('strong').textContent = strength === 0 ? 'Source off'
      : time < rise ? 'Starting' : time > fade ? 'Fading out' : 'Source on';
  }

  function show(position) {
    frame = Math.min(last, Math.round(position));
    const seconds = frame / fps;
    range.value = String(frame);
    const label = labels?.[frame];
    if (dye) {
      const [amber, cyan] = dye[frame];
      sample.textContent = cyan > 2 * amber ? 'Mostly cyan' : amber > 2 * cyan ? 'Mostly amber' : 'Both dyes';
      sample.style.setProperty('--dye', cyan > 2 * amber ? '#69e2e6' : amber > 2 * cyan ? '#ffc182' : '#ebebd5');
    }
    const value = label ?? seconds.toFixed(2) + ' seconds';
    range.setAttribute('aria-valuetext', sample ? value + ', ' + sample.textContent : value);
    readout.textContent = label ?? seconds.toFixed(2) + ' s';
    for (const cue of cues) cue.setAttribute('aria-pressed', String(Number(cue.dataset.seek) === seconds));
    if (pulse) showPulse();
  }

  function sync() {
    cancelAnimationFrame(paintId);
    if (loading || video.controls) return;
    const current = Math.floor(video.currentTime * fps + .0001);
    if (current !== frame) show(current);
    play.textContent = video.paused ? (video.ended ? 'Replay' : 'Play') : 'Pause';
    if (!video.paused) paintId = requestAnimationFrame(sync);
  }

  function finishLoading() {
    loading = undefined;
    controls.removeAttribute('aria-busy');
    status.textContent = '';
  }

  function restoreNative() {
    loading?.abort();
    finishLoading();
    playAfterLoad = false;
    cancelAnimationFrame(paintId);
    controls.hidden = true;
    video.controls = true;
    if (objectURL) URL.revokeObjectURL(objectURL);
    objectURL = undefined;
    video.removeAttribute('src');
    video.load();
  }

  async function load() {
    // These short, silent recordings load on demand. A local blob
    // also allows frame seeking on static mirrors without HTTP range support.
    loading?.abort();
    const request = new AbortController();
    loading = request;
    controls.setAttribute('aria-busy', 'true');
    status.textContent = 'Loading film…';
    const source = mobile?.matches ? sources[0] : sources.at(-1);
    try {
      const response = await fetch(source.src, { signal: request.signal });
      if (!response.ok) throw new Error('Film unavailable');
      const blob = await response.blob();
      if (request !== loading) return;
      if (objectURL) URL.revokeObjectURL(objectURL);
      objectURL = URL.createObjectURL(blob);
      video.addEventListener('loadedmetadata', () => {
        finishLoading();
        seek(frame, playAfterLoad);
      }, { once: true, signal: request.signal });
      video.src = objectURL;
      video.preload = 'auto';
      video.load();
    } catch {
      if (request === loading) restoreNative();
    }
  }

  function seek(position, playing) {
    show(position);
    playAfterLoad = playing;
    play.textContent = playing ? 'Pause' : 'Play';
    if (!objectURL || loading) {
      if (!loading) load();
      return;
    }
    if (!playing) video.pause();
    video.currentTime = frame / fps;
    if (playing) video.play().catch(sync);
  }

  function pause() {
    playAfterLoad = false;
    video.pause();
    play.textContent = 'Play';
  }

  video.addEventListener('error', () => {
    if (objectURL && video.currentSrc === objectURL) restoreNative();
  });
  for (const event of ['play', 'pause', 'ended', 'seeked']) video.addEventListener(event, sync);
  play.addEventListener('click', () => {
    if (loading ? playAfterLoad : !video.paused) return pause();
    startSequence(pause, video);
    seek(frame === last ? 0 : frame, true);
  });
  range.addEventListener('pointerdown', pause);
  range.addEventListener('keydown', event => {
    // The range may already be on the first or last frame. In that case
    // Home/End won't send an input event, but still need to stop the film.
    if (event.key !== 'Home' && event.key !== 'End') return;
    event.preventDefault();
    seek(event.key === 'Home' ? 0 : last, false);
  });
  range.addEventListener('input', () => seek(range.valueAsNumber, false));
  for (const button of cues) button.addEventListener('click', () => seek(Number(button.dataset.seek) * fps, false));

  // Keep the chosen instant across phone rotation, including a second
  // rotation while a replacement film is still arriving.
  if (mobile) mobile.addEventListener('change', () => {
    if (video.controls || (!loading && !objectURL)) return;
    if (!loading) playAfterLoad = !video.paused;
    video.pause();
    load();
  });
  show(frame);
  video.controls = false;
  controls.hidden = false;
}
