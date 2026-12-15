export const columns = 7;
export const rows = 5;
export const target = { x: 4, y: 2 };

/** @typedef {{ dye: number, u: number, v: number }} Cell */
/** @typedef {{ x: number, y: number }} Point */
/** @typedef {{ field: Cell[], time: number }} GridFrame */
/** @typedef {GridFrame & { position: Point, sample: Cell }} TracerFrame */

const clamp = (value, limit) => Math.min(limit, Math.max(0, value));
const mix = (a, b, weight) => a + (b - a) * weight;

/** @param {Point} point */
function sampleIndices({ x, y }, width = columns, height = rows) {
  const left = Math.floor(x);
  const top = Math.floor(y);
  const right = Math.min(left + 1, width - 1);
  const bottom = Math.min(top + 1, height - 1);
  return [top * width + left, top * width + right, bottom * width + left, bottom * width + right];
}

/** @param {Cell[]} field */
export function sample(field, x, y, width = columns, height = rows) {
  const [a, b, c, d] = sampleIndices({ x, y }, width, height).map(index => field[index]);
  const fractionX = x - Math.floor(x);
  const fractionY = y - Math.floor(y);
  const blend = key => mix(mix(a[key], b[key], fractionX), mix(c[key], d[key], fractionX), fractionY);
  return { dye: blend('dye'), u: blend('u'), v: blend('v') };
}

const steps = 3;
// Pad the field so the visible patch stays clear of the clamped boundary.
const padding = 6;
const paddedWidth = columns + 2 * padding;
const paddedHeight = rows + 2 * padding;

const initialField = Array.from({ length: paddedWidth * paddedHeight }, (_, index) => {
  const x = index % paddedWidth - padding;
  const y = Math.floor(index / paddedWidth) - padding;
  return {
    dye: Math.exp(-((x - 1.5) ** 2 + (y - 2.95) ** 2) / 0.85),
    u: 0.85,
    v: 0.35 * (x - 3.2),
  };
});

/** @param {Cell[]} field */
function crop(field) {
  return Array.from({ length: rows * columns }, (_, index) => {
    const x = index % columns + padding;
    const y = Math.floor(index / columns) + padding;
    return field[y * paddedWidth + x];
  });
}

/** @param {Point} position @param {Cell} velocity */
export function traceBack({ x, y }, { u, v }) {
  return { x: x - u, y: y - v };
}

/** @param {Cell[]} field @param {Cell[]} [heldVelocity] */
function advect(field, heldVelocity) {
  return (heldVelocity ?? field).map((velocity, index) => {
    const destination = { x: index % paddedWidth, y: Math.floor(index / paddedWidth) };
    const departure = traceBack(destination, velocity);
    const x = clamp(departure.x, paddedWidth - 1);
    const y = clamp(departure.y, paddedHeight - 1);
    const result = sample(field, x, y, paddedWidth, paddedHeight);
    return heldVelocity ? { ...velocity, dye: result.dye } : result;
  });
}

const initialCrop = crop(initialField);
/** @type {GridFrame[]} */
const transport = [{ field: initialCrop, time: 0 }];
/** @type {TracerFrame[]} */
const tracer = [];
let evolvingField = initialField;
let dyeField = initialField;
let position = { x: 1.65, y: 3.2 };
for (let time = 0; time <= steps; time++) {
  const velocity = sample(initialCrop, position.x, position.y);
  tracer.push({ field: time === 0 ? initialCrop : crop(dyeField), position, time, sample: velocity });
  if (time === steps) break;

  position = { x: position.x + velocity.u, y: position.y + velocity.v };
  dyeField = advect(dyeField, initialField);
  evolvingField = advect(evolvingField);
  transport.push({ field: crop(evolvingField), time: time + 1 });
}

export const advectionTimelines = { tracer, transport };

const previous = transport[steps - 1];
const next = transport[steps];
const departure = traceBack(target, previous.field[target.y * columns + target.x]);

export const advectionUpdate = { previous, next, departure, donors: sampleIndices(departure) };

const maxSpeed = Math.max(...transport.flatMap(({ field }) => field.map(({ u, v }) => Math.hypot(u, v))));
const center = (index, count) => `${100 * (index + 0.5) / count}%`;

/** @param {Cell} sample */
export function directionLabel({ u, v }) {
  const horizontal = Math.abs(u) > 0.035;
  const vertical = Math.abs(v) > Math.max(0.035, Math.abs(u) * 0.18);
  if (!horizontal && !vertical) return 'nearly still';
  const axes = [];
  if (vertical) axes.push(v < 0 ? 'up' : 'down');
  if (horizontal) axes.push(u < 0 ? 'left' : 'right');
  return axes.join(' and ');
}

/** @param {Point} point */
export function gridPointStyle({ x, y }) {
  return { left: center(x, columns), top: center(y, rows) };
}

/** @param {number} index */
export function cellCenterStyle(index) {
  return gridPointStyle({ x: index % columns, y: Math.floor(index / columns) });
}

/** @param {Cell} cell */
export function cellStyle({ dye, u, v }) {
  return {
    '--dye': dye,
    '--speed': Math.hypot(u, v) / maxSpeed,
    '--direction': `${Math.atan2(v, u)}rad`,
  };
}
