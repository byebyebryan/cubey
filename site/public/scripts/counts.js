// The static build assigns one fixed code to each page. Never count
// previews, playback, lesson steps, simulations or hash navigation.
(() => {
  if (location.origin !== 'https://dev.byebyebryan.com' || window.top !== window ||
      navigator.globalPrivacyControl || navigator.doNotTrack === '1' || window.doNotTrack === '1') return;
  const { page, code } = document.currentScript.dataset;
  if (location.pathname.replace(/\/index\.html$/, '/') !== '/cubey' + page ||
      !/^(cubey|c-[a-z0-9-]{1,30})$/.test(code)) return;
  function open() {
    try {
      fetch('https://yupu-events.byebyebryan.com/api/event', {
        method: 'POST', body: code, keepalive: true, credentials: 'omit',
        referrerPolicy: 'no-referrer', redirect: 'error',
      }).catch(() => {});
    } catch { /* A blocked counter should never interrupt a demo. */ }
  }
  if (document.prerendering) document.addEventListener('prerenderingchange', open, { once: true });
  else open();
})();
