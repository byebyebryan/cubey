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

const contents = document.querySelector('.lesson-contents');
if (contents) {
  const links = [...contents.querySelectorAll('a[href^="#"]')];
  const chapters = links.map(link => document.getElementById(link.hash.slice(1)));
  const showcase = document.getElementById('showcase');
  let scheduled = false;
  function markChapter() {
    scheduled = false;
    const top = Math.min(140, innerHeight * .22);
    const active = showcase.getBoundingClientRect().top <= top ? -1 :
      chapters.findLastIndex(chapter => chapter.getBoundingClientRect().top <= top);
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

const projectionFilm = document.querySelector('[data-responsive-plume]');
if (projectionFilm) {
  const poster = projectionFilm.parentElement.querySelector('picture img');
  const syncPoster = () => {
    if (poster.currentSrc) projectionFilm.poster = poster.currentSrc;
  };
  poster.addEventListener('load', syncPoster);
  syncPoster();
  const query = matchMedia(projectionFilm.querySelector('source[media]').media);
  let restore;
  // Re-run native source selection on rotation. Carry the reader's place across
  // the two encodings, including a second resize while metadata is loading.
  query.addEventListener('change', () => {
    if (projectionFilm.readyState > 0 && !restore) {
      restore = { time: projectionFilm.currentTime, playing: !projectionFilm.paused };
    }
    projectionFilm.load();
    if (restore) projectionFilm.preload = 'metadata';
  });
  projectionFilm.addEventListener('loadedmetadata', () => {
    if (!restore) return;
    const { time, playing } = restore;
    restore = undefined;
    projectionFilm.currentTime = time;
    if (playing) projectionFilm.play().catch(() => {});
  });
}
