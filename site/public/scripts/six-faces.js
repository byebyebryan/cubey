// The projection operator gives each axis a lower and an upper face.
// All six values are already signed with the same convention (positive out).
export const net = values => values.reduce((a, b) => a + b, 0);
export function balance(values) {
  const sides = net(values.slice(0, 4));
  const depth = net(values.slice(4));
  return {sides, depth, residual: sides + depth};
}

export function flowLabel(value, precision = 3) {
  return Math.abs(value).toFixed(precision) + (value < 0 ? ' in' : value > 0 ? ' out' : '');
}

export function cellScene(turn, flow) {
  const t = turn / 100;
  const yaw = 38 * Math.PI / 180 * t;
  const pitch = 32 * Math.PI / 180 * t;
  const scale = 121 - 20 * t;
  const project = ([x, y, z]) => [
    322 + scale * (Math.cos(yaw) * x - Math.sin(yaw) * z),
    210 + scale * (Math.sin(pitch) * (Math.sin(yaw) * x + Math.cos(yaw) * z) - Math.cos(pitch) * y),
  ];
  const fixed = x => Number(x.toFixed(2));
  const point = p => project(p).map(fixed).join(',');
  const line = (a, b, color, width, opacity) =>
    `<path d="M${point(a)}L${point(b)}" fill="none" stroke="${color}" stroke-width="${width}" opacity="${opacity}"/>`;
  const polygon = (corners, fill, opacity) =>
    `<polygon points="${corners.map(point).join(' ')}" fill="${fill}" opacity="${opacity}"/>`;
  const ring = z => [[-.5,-.5,z],[.5,-.5,z],[.5,.5,z],[-.5,.5,z]];

  // Keep the x-y grid passing through the cell center while the view turns.
  let svg = polygon([[-1.5,-1.5,0],[1.5,-1.5,0],[1.5,1.5,0],[-1.5,1.5,0]], '#344b53', .30);
  for (let j = -1.5; j <= 1.5; j++) {
    svg += line([-1.5,j,0], [1.5,j,0], '#90abb4', 1.5, .51 - .20*t);
    svg += line([j,-1.5,0], [j,1.5,0], '#90abb4', 1.5, .51 - .20*t);
  }
  const near = ring(.5), far = ring(-.5);
  svg += polygon(far, '#415d64', .38);
  svg += polygon([far[1],far[2],near[2],near[1]], '#688b8b', .28);
  svg += polygon([far[2],far[3],near[3],near[2]], '#89a7a6', .32);
  svg += polygon(near, '#517280', .42);
  for (let i = 0; i < 4; i++) {
    const j = (i + 1) % 4;
    svg += line(far[i], far[j], '#a9c3c9', 2, i === 1 || i === 2 ? .86 : .42);
    svg += line(far[i], near[i], '#b5ccd1', 2, i === 0 ? .39 : .9);
    svg += line(near[i], near[j], '#d9eeec', 2.2, .92);
  }

  const directions = [[-1,0,0],[1,0,0],[0,-1,0],[0,1,0],[0,0,-1],[0,0,1]];
  function arrow(index) {
    const value = flow[index];
    const direction = directions[index];
    const color = value < 0 ? '#68bfff' : '#ff956b';
    // Give even the nearly stationary face a visible head at the reversal.
    const span = Math.sign(value) * (.16 + .85 * Math.sqrt(Math.abs(value)));
    const start = direction.map(x => x * (.695 - .5 * span));
    const end = direction.map(x => x * (.695 + .5 * span));
    const [x, y] = project(start);
    const [x1, y1] = project(end);
    const length = Math.hypot(x1 - x, y1 - y);
    const theta = Math.atan2(y1 - y, x1 - x) * 180 / Math.PI;
    const head = Math.min(17, length * .49), wide = head * .79;
    const thick = Math.min(5.2, wide * .54);
    const path = `M0,${-thick}H${length-head}V${-wide}L${length},0L${length-head},${wide}V${thick}H0Z`;
    return `<path d="${path}" transform="translate(${fixed(x)} ${fixed(y)}) rotate(${fixed(theta)})" fill="${color}" stroke="#0b1720" stroke-width="2.5" paint-order="stroke fill" stroke-linejoin="round"/>`;
  }
  for (let i = 0; i < 4; i++) svg += arrow(i);
  if (t > .35) {
    svg += `<g opacity="${Math.min(1, (t - .35) / .37)}">`;
    for (const i of [4, 5]) {
      const z = i === 4 ? -1 : 1;
      const end = project([0, 0, 1.48 * z]);
      svg += line([0,0,1.34*z], [0,0,1.6*z], '#a6bdca', 1.5, .96);
      svg += arrow(i);
      svg += `<text x="${fixed(end[0]-16*z)}" y="${fixed(end[1]+(i===4?-8:20))}" text-anchor="${i===4?'start':'end'}" fill="#d9e8ec" stroke="#101e28" stroke-width="6" paint-order="stroke fill" font-size="21" font-weight="530">${i===4?'Back':'Front'}</text>`;
    }
    svg += '</g>';
  }
  return svg + '<circle cx="322" cy="210" r="4.8" stroke="#0e2028" stroke-width="2.5" fill="#ecf3ec"/>';
}
