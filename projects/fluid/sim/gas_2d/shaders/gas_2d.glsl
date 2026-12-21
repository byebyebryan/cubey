#include "gas.glsl"

// Interior cells 1..grid-1 hold centered material. flow.xy stores the
// velocities at a cell's lower x and y faces, in cell widths per tick.
// The outer ring holds zero pressure and the last pair of exterior faces.
struct Cell {
    vec4 matter; // excess heat, unspent fuel, smoke tracer, fuel used this tick
    vec4 flow;   // u, v, target net outflow, plate heat or pressure
};

#ifndef FIELD
#define FIELD
#endif
layout(set=0, binding=0, std430) FIELD buffer State { Cell field[]; };
layout(set=0, binding=1, std430) FIELD buffer Prediction { Cell pred[]; };
layout(set=0, binding=2, std430) FIELD buffer Forcing { Cell source[]; };
layout(set=0, binding=3, std430) FIELD buffer Pressure { float pressure[]; };

const ivec2 X = ivec2(1, 0);
const ivec2 Y = ivec2(0, 1);
ivec2 grid() { return ivec2(pc.grid.xy); }
float scale() { return float(pc.grid.y) / 225.0; }
bool flame() { return pc.stepInfo.w == 0u; }
bool rollingCap() { return pc.stepInfo.w == 2u; }
// Keep the requested and measured divergence views on the same fixed
// scale throughout a run, including after the pulse ends.
float peakExpansion() { return rollingCap() ? 0.214 : 0.155; }
bool outside(ivec2 p) { return any(greaterThan(p, grid())); }
bool edge(ivec2 p) { return any(lessThanEqual(p, ivec2(0))) || any(greaterThanEqual(p, grid())); }
int at(ivec2 p) {
    ivec2 q = clamp(p, ivec2(0), grid());
    return q.x + q.y * (grid().x + 1);
}
vec2 world(ivec2 p) { return (vec2(p) - vec2(grid()) * 0.5) / scale() + vec2(200, 112.5); }
vec2 velocity(ivec2 p) { return field[at(p)].flow.xy; }
vec2 center(ivec2 p) {
    return (velocity(p) + vec2(velocity(p + X).x, velocity(p + Y).y)) * 0.5;
}
vec4 mix4(vec4 a, vec4 b, vec4 c, vec4 d, vec2 f) {
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}
vec4 material(vec2 p) {
    ivec2 q = ivec2(floor(p));
    return mix4(field[at(q)].matter, field[at(q + X)].matter, field[at(q + Y)].matter,
                field[at(q + X + Y)].matter, fract(p));
}
vec2 flowAt(vec2 p) {
    ivec2 q = ivec2(floor(p));
    vec2 f = fract(p);
    return mix(mix(velocity(q), velocity(q + X), f.x),
               mix(velocity(q + Y), velocity(q + X + Y), f.x), f.y);
}
