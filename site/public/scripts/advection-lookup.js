for (const lookup of document.querySelectorAll('[data-advection-lookup]')) {
  const controls = lookup.querySelector('[data-lookup-controls]');
  const buttons = [...controls.querySelectorAll('[data-lookup-button]')];
  const notes = [...lookup.querySelectorAll('[data-lookup-note]')];

  function showPhase(phase) {
    lookup.dataset.lookupPhase = phase;
    for (const button of buttons) {
      button.setAttribute('aria-pressed', String(button.dataset.lookupButton === phase));
    }
    for (const note of notes) {
      note.setAttribute('aria-hidden', String(note.dataset.lookupNote !== phase));
    }
  }

  for (const button of buttons) {
    button.addEventListener('click', () => showPhase(button.dataset.lookupButton));
  }
  showPhase(buttons[0].dataset.lookupButton);
  controls.hidden = false;
}
