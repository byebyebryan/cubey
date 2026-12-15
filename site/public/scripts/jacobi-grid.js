export const GRID_SIZE = 5;
export const CELL_COUNT = GRID_SIZE * GRID_SIZE;
export const CENTER_CELL = { x: 2, y: 2 };
export const CENTER_INDEX = CENTER_CELL.y * GRID_SIZE + CENTER_CELL.x;
export const BELOW_INDEX = CENTER_INDEX + GRID_SIZE;
// y increases downward. One upward push crosses the edge below C.
export const ORIGINAL_SHARED_FLOW = -1.35;

export const DIVERGENCE = new Float64Array(CELL_COUNT);
DIVERGENCE[CENTER_INDEX] = ORIGINAL_SHARED_FLOW;
DIVERGENCE[BELOW_INDEX] = -ORIGINAL_SHARED_FLOW;

export const ZERO_PRESSURE = new Float64Array(CELL_COUNT);

export function updatePressure(source) {
  const destination = new Float64Array(CELL_COUNT);
  for (let y = 1; y < GRID_SIZE - 1; y += 1) {
    for (let x = 1; x < GRID_SIZE - 1; x += 1) {
      const index = y * GRID_SIZE + x;
      const neighbors = source[index - GRID_SIZE]
        + source[index + GRID_SIZE]
        + source[index - 1]
        + source[index + 1];
      destination[index] = (neighbors - DIVERGENCE[index]) / 4;
    }
  }
  return destination;
}

export const FIRST_PRESSURE = updatePressure(ZERO_PRESSURE);
export const SECOND_PRESSURE = updatePressure(FIRST_PRESSURE);

export const PASSES = [
  { source: ZERO_PRESSURE, result: FIRST_PRESSURE, sourceName: 'A', destinationName: 'B' },
  { source: FIRST_PRESSURE, result: SECOND_PRESSURE, sourceName: 'B', destinationName: 'A' },
];

export const formatPressure = (value) => {
  if (Math.abs(value) < 0.0000001) return '0';
  return `${value < 0 ? '−' : ''}${Math.abs(value).toFixed(4)}`;
};

export const formatSignedPressure = (value) => {
  if (Math.abs(value) < 0.0000001) return '0';
  return `${value < 0 ? '−' : '+'}${Math.abs(value).toFixed(4)}`;
};

export const formatPressureGlyph = (value, boundary = false) => {
  if (boundary) return '0';
  if (Math.abs(value) < 0.0000001) return '·';
  return value < 0 ? '−' : '+';
};
