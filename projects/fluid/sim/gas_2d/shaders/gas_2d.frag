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

vec3 dusk(vec2 uv) {
    float distanceFromCenter = length((uv - vec2(0.5, 0.48)) * vec2(0.91, 1.0));
    vec3 sky = mix(vec3(0.50, 0.49, 0.59), vec3(0.93, 0.80, 0.71), smoothstep(-0.04, 0.64, uv.y));
    sky = mix(sky, vec3(0.44, 0.47, 0.63), smoothstep(0.62, 1.04, uv.y));
    sky += vec3(0.112, 0.005, -0.145) * exp(-54.0 * pow(abs(uv.y - 0.67), 2.0));
    return sky * (1.03 - 0.24 * distanceFromCenter);
}

float ridgeHeight(float x) {
    float i = floor(x);
    vec2 knots = fract(sin(vec2(i, i + 1.0) * 113.01 + 94.1) * 4317.164);
    return mix(knots.x, knots.y, smoothstep(0.0, 1.0, fract(x)));
}

float ridgeProfile(float x) {
    return 0.084 * ridgeHeight(x * 6.0) + 0.026 * ridgeHeight(x * 17.0 + 7.0)
         + 0.013 * ridgeHeight(x * 39.0) + 0.0061 * ridgeHeight(x * 95.0 + 6.0)
         + 0.0028 * ridgeHeight(x * 183.0);
}

float belowRidge(float y, float height) {
    return 1.0 - smoothstep(height - 0.0008, height + 0.0008, y);
}

// A low, stationary horizon makes the rise visible even after the flash fades.
vec3 mountainSky(vec2 uv) {
    float warmth = exp(-15.0 * pow(abs(uv.y - 0.215), 2.0));
    vec3 sky = dusk(uv) + vec3(0.165, 0.079, -0.014) * warmth;
    sky = mix(sky, vec3(0.358, 0.38, 0.573), 0.55 * smoothstep(0.72, 1.0, uv.y));
    float x = uv.x, y = uv.y * 1.14;
    if (y > 0.40) return sky;

    float sides = smoothstep(0.04, 0.58, abs(0.48 - x));
    float left = smoothstep(0.55, 0.94, 1.0 - x);
    float right = smoothstep(0.52, 1.12, x);
    float farRidge = 0.102 + ridgeProfile((x - 0.23) * 1.32) + 0.118 * sides + 0.045 * left;
    float middle = 0.062 + ridgeProfile((x + 0.98) * 0.98) + 0.115 * right + 0.033 * sides;
    float nearRidge = 0.015 + ridgeProfile((x + 17.93) * 1.67) * 0.78 + 0.07 * sides + 0.045 * left;
    float valley = 0.024 + ridgeProfile((x + 4.03) * 0.63) * 0.37 + 0.012 * right;
    vec3 rose = mix(vec3(0.825, 0.537, 0.494), vec3(0.585, 0.442, 0.557), sides * 0.87);
    vec3 mauve = mix(vec3(0.642, 0.420, 0.485), vec3(0.33, 0.30, 0.445), sides);
    vec3 indigo = mix(vec3(0.343, 0.294, 0.407), vec3(0.185, 0.201, 0.315), sides);
    vec3 hills = mix(sky, rose, belowRidge(y, farRidge));
    hills = mix(hills, mauve, belowRidge(y, middle));
    hills = mix(hills, indigo, belowRidge(y, nearRidge));
    hills = mix(hills, vec3(0.158, 0.165, 0.248), belowRidge(y, valley));
    return mix(sky, hills, 0.88);
}

// Sample the tracer toward the light to give the folds a shaded side.
vec3 smokeColor(vec2 p, float density) {
    float shadow = 0.0;
    for (int i = 1; i <= 8; ++i) {
        float depth = 2.2 * float(i);
        shadow += material(p + vec2(-0.51, 1.0) * scale() * depth).z;
    }
    float nearLight = material(p + vec2(-0.9, 1.1) * scale()).z;
    float farSide = material(p + vec2(0.6, -1.0) * scale()).z;
    float side = clamp(2.0 * (farSide - nearLight), -0.4, 1.0);
    float direct = exp(-0.49 * shadow);
    float lit = 0.135 + 0.13 * direct + 0.06 * (1.0 - density) + 0.09 * side;
    vec3 ash = vec3(1.09, 0.88, 0.77) * lit + vec3(0.02, 0.03, 0.04);
    return ash + vec3(0.21, 0.105, 0.03) * direct * sqrt(density);
}

vec3 rollingPlume(vec2 p, vec2 pos, vec4 m, vec2 glows, float halo, vec3 sky) {
    // The flash dies sooner than the heat driving buoyancy. Only the
    // rendered light and opacity use this clock. Both fields keep moving.
    float age = max(0.0, float(pc.stepInfo.x) - 1.0) / 30.0;
    float flash = exp(-2.38 * age);
    float radiance = (0.50 * halo + 0.50 * glows.x) * flash;
    vec3 base = sky + vec3(0.46, 0.17, 0.024) * radiance;
    float density = max(0.0, m.z);
    if (density > 0.0) {
        float opacity = 1.0 - exp(-7.6 * pow(density, 1.50) * exp(-0.32 * age)
                                  * (1.0 - 0.84 * smoothstep(2.0, 5.4, age)));
        vec3 smoke = smokeColor(p, density) + vec3(1.03, 0.42, 0.105) * radiance;
        base = mix(base, smoke, opacity);
    }
    float hotSpot = smoothstep(0.55, 1.75, m.x);
    float hotArea = 0.58 * m.x + 0.30 * glows.x + 0.12 * glows.y;
    float top = smoothstep(76.0, 110.0, pos.y);
    float shield = 0.38 + 0.62 * smoothstep(0.1, 0.55, density);
    float energy = max(0.0, (1.02 + 0.23 * hotSpot) * flash * hotArea - 0.125);
    energy *= shield * (0.65 + 0.35 * top);
    vec3 fire = incandescent(energy * 1.11) * vec3(1.0, 1.14, 1.06);
    return base * (1.0 - 0.83 * smoothstep(0.03, 0.6, energy)) + fire;
}

float heatSignal(vec2 p) {
    return 1.0 - exp(-4.0 * max(material(p).x, 0.0));
}

// Soften the gradient across the diagonals to keep slats continuous at hot edges.
// The exaggerated displacement affects the background alone.
vec2 heatGradient(vec2 p, float radius) {
    vec2 x = vec2(radius * scale(), 0.0);
    vec2 y = x.yx;
    vec2 axial = vec2(heatSignal(p - x) - heatSignal(p + x),
                      heatSignal(p - y) - heatSignal(p + y));
    float bl = heatSignal(p - x - y), br = heatSignal(p + x - y);
    float tl = heatSignal(p - x + y), tr = heatSignal(p + x + y);
    return 0.52 * axial + 0.24 * vec2(bl + tl - br - tr, bl + br - tl - tr);
}

vec3 blueSlats(vec2 pos) {
    float x = fract((pos.x + 10.0) / 30.0);
    float light = 0.20 + 0.80 * smoothstep(19.0, 119.0, pos.y);
    float front = smoothstep(0.03, 0.128, x) * (1.0 - smoothstep(0.215, 0.268, x));
    float side = smoothstep(0.264, 0.297, x) * (1.0 - smoothstep(0.30, 1.0, x));
    float glint = smoothstep(0.168, 0.21, x) * (1.0 - smoothstep(0.206, 0.23, x));
    float falloff = 1.0 - smoothstep(0.35, 1.13, abs(pos.x - 197.0) / 200.0);
    vec3 wall = mix(vec3(21,16,26), vec3(24,48,70), light);
    wall += vec3(34,45,56) * front;
    wall += vec3(15,18,19) * side;
    wall += vec3(10,15,17) * glint;
    return wall * ((0.38 + 0.62 * falloff) * (0.4 + 0.6 * light));
}

vec3 beauty(vec2 p, vec2 pos, vec4 m, bool showBackdrop) {
    ivec2 q = ivec2(floor(p));
    vec2 glows = mix4(source[at(q)].matter, source[at(q+X)].matter, source[at(q+Y)].matter,
                       source[at(q+X+Y)].matter, fract(p)).xy;
    float halo = dot(glows, vec2(0.35, 0.65));
    if (rollingCap()) {
        vec2 uv = pos / vec2(400, 225);
        return rollingPlume(p, pos, m, glows, halo, showBackdrop ? mountainSky(uv) : dusk(uv));
    }
    float t = flame() ? m.x * 1.20 / (1.0 + 0.36 * m.x) : 0.72 * m.x;
    vec2 r = (pos - vec2(200,100)) / vec2(400,225);
    float vignette = max(0.0, 1.0 - 2.3 * dot(r,r));
    float smoke = (24.0 + vignette*31.0) * smoothstep(0.0, 1.0, m.z * (flame() ? 1.6 : 1.1))
                * (1.1 - 0.4 * smoothstep(0.0, 1.0, m.x));
    vec3 bg;
    if (flame() && showBackdrop) {
        // The existing broad glow lets cold regions skip the extra field samples.
        vec2 bend = vec2(0.0);
        if (halo > 0.0 && t < 0.22 && pos.y >= 22.0) {
            bend = 6.2 * heatGradient(p, 4.4) + 5.6 * heatGradient(p, 8.7);
        }
        float soot = smoothstep(0.015, 0.21, m.z);
        bg = mix(blueSlats(pos + bend), vec3(23,14,22) + vec3(0.7,0.63,0.72) * smoke, soot);
        bg += vec3(6,0,0) * soot;
    } else {
        bg = vec3(1,1.21,1.57) * (6.0 + 9.0 * vignette) + vec3(1.08,1,1.05) * smoke;
    }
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
    if (view == 0u) color = beauty(p, pos, m, true);
    else if (flame() && view == 1u)
        color = mix(base, vec3(0.26,0.91,0.97), sqrt(clamp(m.y / 1.35,0.0,1.0)));
    else if (view == (flame() ? 2u : 1u))
        color = mix(base, vec3(1,0.51,0.15), sqrt(clamp(m.x / 2.0,0.0,1.0)));
    else if (flame() && view == 3u)
        color = mix(base, vec3(1,0.85,0.38), sqrt(clamp(m.w / 0.125,0.0,1.0)));
    else if (view == (flame() ? 4u : 2u))
        color = arrows(p, base + 0.46 * beauty(p, pos, m, false));
    else {
        ivec2 q = ivec2(round(p));
        vec2 v = velocity(q);
        float div = velocity(q+X).x - v.x + velocity(q+Y).y - v.y;
        float z = (view == 3u ? field[at(q)].flow.z : div) / peakExpansion();
        color = mix(base, z < 0.0 ? vec3(0.23,0.6,1.0) : vec3(1.0,0.4,0.16), clamp(abs(z),0.0,1.0));
    }
    if (any(greaterThan(abs(delta), vec2(200,112.5)))) color = vec3(0.015,0.025,0.035);
    outColor = vec4(cubey_srgb_to_linear(clamp(color,vec3(0.0),vec3(1.0))),1.0);
}
