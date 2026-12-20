#version 450
#extension GL_GOOGLE_include_directive : require

#define FIELD readonly
#include "gas_2d.glsl"
#include "cubey/color_space.glsl"

layout(location=0) in vec2 screen;
layout(location=0) out vec4 outColor;

vec3 incandescent(float temperature) {
    const vec3 ramp[9] = vec3[9](
        vec3(0), vec3(68,10,12), vec3(156,25,12), vec3(233,59,9), vec3(255,121,17),
        vec3(255,184,50), vec3(255,229,117), vec3(255,250,200), vec3(255,255,237));
    float t = clamp(temperature * 7.0, 0.0, 7.9999);
    return mix(ramp[int(t)], ramp[int(t)+1], fract(t)) / 255.0;
}

vec3 beauty(vec2 p, vec2 pos, vec4 m) {
    ivec2 q = ivec2(floor(p));
    vec2 glows = mix4(source[at(q)].matter, source[at(q+X)].matter, source[at(q+Y)].matter,
                       source[at(q+X+Y)].matter, fract(p)).xy;
    float halo = dot(glows, vec2(0.35, 0.65));
    float t = flame() ? m.x * 1.20 / (1.0 + 0.36 * m.x) : 0.72 * m.x;
    vec2 r = (pos - vec2(200,100)) / vec2(400,225);
    float vignette = max(0.0, 1.0 - 2.3 * dot(r,r));
    float smoke = (24.0 + vignette*31.0) * smoothstep(0.0, 1.0, m.z * (flame() ? 1.6 : 1.1))
                * (1.1 - 0.4 * smoothstep(0.0, 1.0, m.x));
    vec3 bg = vec3(1,1.21,1.57) * (6.0 + 9.0 * vignette) + vec3(1.08,1,1.05) * smoke;
    vec3 color = incandescent(t) + (1.0 - smoothstep(0.0, 0.22, t))
               * (bg + vec3(172,65,12) * halo) / 255.0;
    if (flame() && pos.y < 22.0) {
        float x = abs(pos.x - 175.0);
        float l = exp(-0.33 * (22.0-pos.y)) * (1.0 - smoothstep(44.0,59.0,x))
                * (0.02 + min(1.0, 8.0 * glows.y));
        color = (vec3(7,10,15) + l * vec3(135,28,1.7)) / 255.0;
        if (pos.y > 21.0 && x < 39.0) color += vec3(0.47,0.22,0.09) * min(1.0, m.x * 2.0);
    }
    return color;
}

float segment(vec2 p, vec2 a, vec2 b) {
    vec2 d = b-a;
    return length(p - a - d * clamp(dot(p-a,d)/dot(d,d),0.0,1.0));
}
vec3 arrows(vec2 p, vec3 backdrop) {
    float gap = 12.0 * scale();
    vec2 q = round(p / gap) * gap;
    vec2 v = center(ivec2(round(q))) / scale();
    float speed = length(v);
    if (speed < 0.015) return backdrop;
    vec2 d = v / speed;
    vec2 r = (p - q) / scale();
    vec2 a = vec2(dot(r,d), dot(r,vec2(-d.y,d.x)));
    float halfSize = 1.6 + 3.2 * (1.0 - exp(-speed * 0.6));
    float line = min(segment(a, vec2(-halfSize,0), vec2(halfSize,0)),
                     segment(vec2(a.x,abs(a.y)), vec2(halfSize,0), vec2(halfSize-2.0,1.6)));
    float alpha = (1.0 - smoothstep(0.29,0.68,line)) * (0.26 + 0.74 * smoothstep(0.0,1.3,speed));
    return mix(backdrop, vec3(0.83,0.99,1.0), alpha);
}
void main() {
    // The viewport always sees the same framing, including in a resized window.
    vec2 fit = pc.outputSize.xy / vec2(400,225);
    vec2 delta = (screen - 0.5) * pc.outputSize.xy / min(fit.x, fit.y);
    vec2 pos = delta + vec2(200,112.5);
    vec2 p = delta * scale() + vec2(grid()) * 0.5;
    vec4 m = material(p);
    uint view = pc.stepInfo.y;
    vec3 base = vec3(0.032,0.064,0.085);
    vec3 color = base;
    if (view == 0u) color = beauty(p,pos,m);
    else if (flame() && view == 1u)
        color = mix(base, vec3(0.26,0.91,0.97), sqrt(clamp(m.y / 1.35,0.0,1.0)));
    else if (view == (flame() ? 2u : 1u))
        color = mix(base, vec3(1,0.51,0.15), sqrt(clamp(m.x / 2.0,0.0,1.0)));
    else if (flame() && view == 3u)
        color = mix(base, vec3(1,0.85,0.38), sqrt(clamp(m.w / 0.125,0.0,1.0)));
    else if (view == (flame() ? 4u : 2u))
        color = arrows(p, base + 0.46 * beauty(p,pos,m));
    else {
        ivec2 q = ivec2(round(p));
        vec2 v = velocity(q);
        float div = velocity(q+X).x - v.x + velocity(q+Y).y - v.y;
        float z = (view == 3u ? field[at(q)].flow.z : div) / 0.155;
        color = mix(base, z < 0.0 ? vec3(0.23,0.6,1.0) : vec3(1.0,0.4,0.16), clamp(abs(z),0.0,1.0));
    }
    if (any(greaterThan(abs(delta), vec2(200,112.5)))) color = vec3(0.015,0.025,0.035);
    outColor = vec4(cubey_srgb_to_linear(clamp(color,vec3(0.0),vec3(1.0))),1.0);
}
