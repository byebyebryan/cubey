import {
  CENTER_CELL,
  DIVERGENCE,
  GRID_SIZE,
  PASSES,
  formatPressure,
  formatPressureGlyph,
  formatSignedPressure,
} from './jacobi-grid.js';

for (const root of document.querySelectorAll('[data-pressure-jacobi]')) {
  const passButtons = [...root.querySelectorAll('[data-jacobi-pass-button]')];
  const controls = root.querySelector('.pressure-jacobi__controls');
  const stageButtons = [...root.querySelectorAll('[data-jacobi-stage]')];
  const status = root.querySelector('[data-jacobi-status]');
  const note = root.querySelector('[data-jacobi-note]');
  const readoutTitle = root.querySelector('[data-jacobi-readout-title]');
  const equationText = root.querySelector('[data-jacobi-equation]');
  const selectedValue = root.querySelector('[data-jacobi-selected-value]');
  const roleNodes = new Map([...root.querySelectorAll('[data-jacobi-grid]')].map((grid) => [
    grid.dataset.jacobiGrid,
    { grid, role: grid.querySelector('[data-jacobi-role]') },
  ]));
  const neighborNodes = new Map([...root.querySelectorAll('[data-jacobi-neighbor]')].map((node) => [node.dataset.jacobiNeighbor, node]));
  let currentPass = 1;

  function selectedNeighbors(source, x, y) {
    return {
      up: source[(y - 1) * GRID_SIZE + x],
      down: source[(y + 1) * GRID_SIZE + x],
      left: source[y * GRID_SIZE + x - 1],
      right: source[y * GRID_SIZE + x + 1],
    };
  }

  function setGrid(gridName, values, role, target, markedNeighbors, showResult) {
    const record = roleNodes.get(gridName);
    if (!record) return;
    record.role.textContent = role;
    for (const cell of record.grid.querySelectorAll('[data-jacobi-cell]')) {
      const y = Number(cell.dataset.row);
      const x = Number(cell.dataset.column);
      const index = y * GRID_SIZE + x;
      const boundary = y === 0 || y === GRID_SIZE - 1 || x === 0 || x === GRID_SIZE - 1;
      const isTarget = Boolean(!markedNeighbors && target && y === target.y && x === target.x);
      const isNeighbor = Boolean(markedNeighbors && (
        (y === target.y - 1 && x === target.x)
        || (y === target.y + 1 && x === target.x)
        || (y === target.y && x === target.x - 1)
        || (y === target.y && x === target.x + 1)
      ));
      const value = boundary ? 0 : (showResult ? values[index] : null);
      const glyph = value === null ? '' : formatPressureGlyph(value, boundary);
      cell.textContent = isNeighbor && value === 0 ? '0' : glyph;
      if (value === null) delete cell.dataset.pressure;
      else cell.dataset.pressure = String(value);
      cell.setAttribute('aria-label', `Cell x=${x}, y=${y}, ${value === null ? 'pressure pending the write stage' : `pressure ${formatPressure(value)}`}${boundary ? ', fixed outer boundary' : ''}${isNeighbor ? ', source for this update' : ''}${isTarget ? ', destination for this update' : ''}`);
      cell.classList.toggle('is-boundary', boundary);
      cell.classList.toggle('is-target', isTarget);
      cell.classList.toggle('is-neighbor', isNeighbor);
    }
  }

  function render(passNumber, phase) {
    const pass = PASSES[passNumber - 1];
    const { x, y } = CENTER_CELL;
    const targetIndex = y * GRID_SIZE + x;
    const neighbors = selectedNeighbors(pass.source, x, y);
    const divergence = DIVERGENCE[targetIndex];
    const result = pass.result[targetIndex];
    const isRead = phase === 'read';
    const isWrite = phase === 'write';
    const isSwap = phase === 'swap';
    const sourceRole = isSwap ? 'destination · next' : 'input';
    const destinationRole = isSwap ? 'input · next' : isRead ? 'destination' : 'output';

    root.dataset.jacobiPass = String(passNumber);
    root.dataset.jacobiPhase = phase;
    for (const button of passButtons) {
      button.setAttribute('aria-pressed', String(Number(button.dataset.jacobiPassButton) === passNumber));
    }
    for (const button of stageButtons) {
      button.setAttribute('aria-pressed', String(button.dataset.jacobiStage === phase));
    }

    // Swap changes the buffer roles. The outlines and calculation still
    // describe the reads and write that just finished.
    setGrid(pass.sourceName, pass.source, sourceRole, CENTER_CELL, true, true);
    setGrid(pass.destinationName, pass.result, destinationRole, CENTER_CELL, false, !isRead);

    readoutTitle.textContent = isSwap
      ? `Completed pass ${passNumber} · cell (${x},${y})`
      : `Pass ${passNumber} target · cell (${x},${y})`;
    for (const [direction, node] of neighborNodes) node.textContent = formatSignedPressure(neighbors[direction]);
    const divergenceTerm = divergence < 0 ? `− (−${Math.abs(divergence).toFixed(2)})` : `− ${divergence.toFixed(2)}`;
    equationText.textContent = `p(${x},${y}) = (${formatPressure(neighbors.up)} + ${formatPressure(neighbors.down)} + ${formatPressure(neighbors.left)} + ${formatPressure(neighbors.right)} ${divergenceTerm}) ÷ 4${isRead ? '' : ' = '}`;
    selectedValue.textContent = formatPressure(result);
    selectedValue.hidden = isRead;

    if (isRead) {
      status.textContent = `Pass ${passNumber} · Read from grid ${pass.sourceName}.`;
      note.textContent = passNumber === 1
        ? 'Read the pressure at the center of each highlighted neighbor. The destination stays blank until Write.'
        : `Read the same four neighbors again. The cell below now supplies ${formatSignedPressure(neighbors.down)} from pass 1.`;
    } else if (isWrite) {
      status.textContent = `Pass ${passNumber} · Write to grid ${pass.destinationName}.`;
      note.textContent = `The four highlighted neighbors on grid ${pass.sourceName} supply one pressure estimate for the outlined cell on grid ${pass.destinationName}. Each of the nine interior cells gets its own update this way.`;
    } else {
      status.textContent = `Pass ${passNumber} · Swap the grid roles.`;
      note.textContent = passNumber === 1
        ? `Grid ${pass.destinationName} becomes the input. On pass 2 the same center cell uses the updated neighbor pressures.`
        : `Grid ${pass.destinationName} becomes the input. Each further pass repeats the cycle.`;
    }
  }

  for (const button of stageButtons) {
    button.addEventListener('click', () => {
      render(currentPass, button.dataset.jacobiStage);
    });
  }

  for (const button of passButtons) {
    button.addEventListener('click', () => {
      currentPass = Number(button.dataset.jacobiPassButton);
      render(currentPass, 'read');
    });
  }

  controls.hidden = false;
  render(currentPass, 'read');
}
