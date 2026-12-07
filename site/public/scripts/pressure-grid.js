export const columns = 7;
export const rows = 5;
const cellCount = columns * rows;
const horizontalStride = columns + 1;
const stepDuration = 0.65;
const impulses = [1.35, 1.05, 0.55, 0, 0];

const horizontalIndex = (x, y) => y * horizontalStride + x;
const verticalIndex = (x, y) => y * columns + x;
const emptyVelocity = () => ({
  u: new Float64Array(horizontalStride * rows),
  v: new Float64Array(columns * (rows + 1)),
});

export const cells = Array.from({ length: cellCount }, (_, index) => {
  const x = index % columns;
  const y = Math.floor(index / columns);
  const neighbors = [];
  if (x > 0) neighbors.push(index - 1);
  if (x + 1 < columns) neighbors.push(index + 1);
  if (y > 0) neighbors.push(index - columns);
  if (y + 1 < rows) neighbors.push(index + columns);
  return { x, y, neighbors, marked: x === 3 && (y === 2 || y === 3) };
});

export const faces = cells.flatMap(({ x, y }, index) => {
  const interior = [];
  if (x + 1 < columns) {
    interior.push({ axis: 'u', index: horizontalIndex(x + 1, y), x: x + 1, y: y + .5,
      from: index, to: index + 1, marked: false });
  }
  if (y + 1 < rows) {
    interior.push({ axis: 'v', index: verticalIndex(x, y + 1), x: x + .5, y: y + 1,
      from: index, to: index + columns, marked: x === 3 && y === 2 });
  }
  return interior;
});
const markedFace = faces.find(face => face.marked);

function sample(values, width, height, x, y) {
  x = Math.min(Math.max(x, 0), width - 1);
  y = Math.min(Math.max(y, 0), height - 1);
  const x0 = Math.floor(x);
  const y0 = Math.floor(y);
  const x1 = Math.min(x0 + 1, width - 1);
  const y1 = Math.min(y0 + 1, height - 1);
  const dx = x - x0;
  const dy = y - y0;
  const top = values[y0 * width + x0] * (1 - dx) + values[y0 * width + x1] * dx;
  const bottom = values[y1 * width + x0] * (1 - dx) + values[y1 * width + x1] * dx;
  return top * (1 - dy) + bottom * dy;
}

function advect(previous) {
  const uAt = (x, y) => sample(previous.u, horizontalStride, rows, x, y - .5);
  const vAt = (x, y) => sample(previous.v, columns, rows + 1, x - .5, y);
  const moved = emptyVelocity();
  for (const face of faces) {
    const { x, y, axis, index } = face;
    const originX = x - stepDuration * uAt(x, y);
    const originY = y - stepDuration * vAt(x, y);
    moved[axis][index] = (axis === 'u' ? uAt : vAt)(originX, originY);
  }
  return moved;
}

export function divergence({ u, v }) {
  return cells.map(({ x, y }) =>
    u[horizontalIndex(x + 1, y)] - u[horizontalIndex(x, y)] +
    v[verticalIndex(x, y + 1)] - v[verticalIndex(x, y)]);
}

function solvePressure(imbalance) {
  let pressure = new Float64Array(cellCount);
  let next = new Float64Array(cellCount);
  for (let sweep = 0; sweep < 320; sweep++) {
    for (let index = 0; index < cellCount; index++) {
      const neighbors = cells[index].neighbors;
      const sum = neighbors.reduce((total, neighbor) => total + pressure[neighbor], 0);
      const jacobi = (sum - imbalance[index]) / neighbors.length;
      next[index] = .2 * pressure[index] + .8 * jacobi;
    }
    [pressure, next] = [next, pressure];
  }
  const mean = pressure.reduce((sum, value) => sum + value, 0) / cellCount;
  return pressure.map(value => value - mean);
}

function simulate() {
  let previous = emptyVelocity();
  return impulses.map(push => {
    const before = advect(previous);
    before.v[verticalIndex(3, 3)] -= push;
    const divBefore = divergence(before);
    const pressure = solvePressure(divBefore);
    const correction = emptyVelocity();
    const after = emptyVelocity();
    for (const { axis, index, from, to } of faces) {
      correction[axis][index] = pressure[from] - pressure[to];
      after[axis][index] = before[axis][index] + correction[axis][index];
    }
    previous = after;
    return { push, before, divBefore, pressure, correction, after, divAfter: divergence(after) };
  });
}

export const frames = simulate();
const maximum = (values) => Math.max(...values.map(Math.abs));
const divergenceLimit = Math.max(...frames.map(frame => maximum(frame.divBefore)));
const pressureLimit = Math.max(...frames.map(frame => maximum(frame.pressure)));
const velocityLimit = Math.max(...frames.flatMap(frame => [frame.before, frame.correction, frame.after]
  .map(velocity => Math.max(maximum(velocity.u), maximum(velocity.v)))));

export const panels = [
  { id: 'before', title: 'Before pressure', caption: 'Brighter arrows show stronger flow. Blue cells have net inflow and orange cells have net outflow.' },
  { id: 'correction', title: 'Pressure correction', caption: 'Gold marks higher pressure and violet marks lower pressure. Correction arrows point toward lower pressure.' },
  { id: 'after', title: 'After pressure', caption: 'The neighboring arrows carry flow around the grid. Dark cells are closer to balance.' },
];

const neutral = [19, 28, 25];
const divergenceColors = [[40, 111, 178], [153, 70, 40]];
const pressureColors = [[83, 73, 136], [168, 120, 61]];

function fieldColor(value, limit, palette) {
  const target = palette[value < 0 ? 0 : 1];
  const amount = Math.sqrt(Math.min(1, Math.abs(value) / limit));
  return `rgb(${neutral.map((channel, index) => Math.round(channel + (target[index] - channel) * amount)).join(' ')})`;
}

export function panelView(frame, id) {
  const pressure = id === 'correction';
  const field = pressure ? frame.pressure : id === 'before' ? frame.divBefore : frame.divAfter;
  const limit = pressure ? pressureLimit : divergenceLimit;
  const palette = pressure ? pressureColors : divergenceColors;
  const velocity = frame[id];
  const arrowValues = faces.map(face => velocity[face.axis][face.index]);
  const edge = velocity.v[markedFace.index];
  const direction = edge < 0 ? 'up' : 'down';
  const slow = Math.abs(edge) < .005;
  return {
    edge: pressure ? (slow ? 'is small' : `points ${direction}`)
      : (slow ? 'nearly still' : `${Math.abs(edge).toFixed(2)} ${direction}`),
    colors: Array.from(field, value => fieldColor(value, limit, palette)),
    labels: pressure ? [] : Array.from(field, (value, index) => {
      if (!cells[index].marked) return '';
      return Math.abs(value) < .005 * limit ? '0' : value < 0 ? '−' : '+';
    }),
    arrows: arrowValues.map((value, index) => {
      const strength = Math.abs(value) / velocityLimit;
      const { axis, marked } = faces[index];
      // Keep one scale across time and panels so weaker motion actually looks weaker.
      const visible = strength >= .018 || (marked && !slow);
      const prominence = Math.min(1, Math.max(0, (strength - .018) / .36));
      return {
        length: visible ? (.085 + .915 * strength) * 100 / columns : 0,
        direction: axis === 'u' ? (value < 0 ? 180 : 0) : (value < 0 ? -90 : 90),
        opacity: visible ? (marked ? 1 : .34 + .66 * prominence) : 0,
        weight: marked ? 1 : prominence,
      };
    }),
  };
}
