const rail = document.querySelector('.study-rail');
const menu = rail.querySelector('.study-menu');
const summary = menu.querySelector('summary');
const from = new URL(location.href).searchParams.get('from');
// Only use compiled links. A pasted query cannot supply a redirect target.
const origin = JSON.parse(rail.dataset.scenes).find(scene => scene.id === from);
if (origin) {
  const back = rail.querySelector('[data-scene-return]');
  back.href = origin.href;
  back.textContent = `Back to ${origin.label} →`;
  const topics = new Set(JSON.parse(rail.dataset.topics).map(href => new URL(href, location.href).pathname));
  for (const link of document.querySelectorAll('main a[href]')) {
    if (link.getAttribute('href').startsWith('#') || link.origin !== location.origin || !topics.has(link.pathname)) continue;
    link.search = '?' + new URLSearchParams({from});
  }
}

document.addEventListener('keydown', event => {
  if (event.key === 'Escape' && menu.open) {
    menu.open = false;
    summary.focus({preventScroll:true});
  }
});
document.addEventListener('click', event => {
  if (!menu.contains(event.target)) menu.open = false;
});
menu.addEventListener('focusout', event => {
  if (event.relatedTarget && !menu.contains(event.relatedTarget)) menu.open = false;
});
menu.addEventListener('click', event => {
  const link = event.target.closest('a');
  if (!link) return;
  menu.open = false;
  if (link.hash && link.getAttribute('href').startsWith('#')) {
    const target = document.getElementById(link.hash.slice(1));
    if (target) {
      if (target.matches('details')) target.open = true;
      target.tabIndex = -1;
      target.focus({preventScroll:true});
    }
  }
});
window.addEventListener('pageshow', () => { menu.open = false; });
function openDetail() {
  const detail = document.getElementById(location.hash.slice(1));
  if (detail?.matches('details')) detail.open = true;
}
window.addEventListener('hashchange', openDetail);
openDetail();
