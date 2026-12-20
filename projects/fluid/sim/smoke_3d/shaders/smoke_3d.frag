#version 450
#extension GL_GOOGLE_include_directive : require

#define RAYMARCH
#include "volume.glsl"
#include "cubey/color_space.glsl"

layout(location=0) in vec2 screen;
layout(location=0) out vec4 outColor;
const vec3 amber = vec3(1.0,0.25,0.063);
const vec3 cyan = vec3(0.016,0.69,0.84);

float jitter(vec2 p) {
    return fract(52.982 * fract(dot(p,vec2(0.06711056,0.00583715))));
}

vec3 section(vec2 clip, uint view) {
    vec3 pos = vec3(0.5 + clip * extent().x / extent().xy, pc.options.w);
    vec2 m = textureLod(dye,pos,0.0).xy;
    if (view == 3u) return 1.0 - exp(-6.0*(amber*m.x + cyan*m.y));
    vec3 v = textureLod(velocity,pos,0.0).xyz * 288.0 / extent().x;
    return (0.5 + 0.5*v/max(0.001,length(v))) * (1.0-exp(-length(v)*2.5));
}

vec3 renderVolume(vec2 clip, uint view) {
    float yaw = radians(pc.camera.x), pitch = radians(pc.camera.y);
    vec3 front = vec3(sin(yaw)*cos(pitch), sin(pitch), cos(yaw)*cos(pitch));
    vec3 right = vec3(cos(yaw),0,-sin(yaw));
    vec3 up = cross(front,right);
    float framing = (0.822 + 0.356*smoothstep(3.36,6.07,timeNow())) / pc.camera.z;
    vec3 origin = (clip.x*right + clip.y*up)*framing;
    if (view == 5u) {
        // A plane normal to the camera. No lighting or integration along
        // the ray, so this view reports the two dyes at a single depth.
        vec3 uv = vec3(0.5) + (origin * extent().x + pc.camera.w * front) / extent();
        vec2 m = textureLod(dye,uv,0.0).xy;
        float total = m.x + m.y;
        vec3 pigment = (m.x*vec3(255,155,76) + m.y*vec3(44,228,245)) / max(total,1e-6);
        return cubey_srgb_to_linear(mix(vec3(13,28,39),pigment,1.0-exp(-19.0*total)) / 255.0);
    }
    vec3 dir = -front * extent().x / extent();
    vec3 start = vec3(0.5) + (origin+0.62*front)*extent().x/extent();
    // Guard rays parallel to an axis, including the exact side view.
    vec3 safeDir = mix(dir,vec3(1e-7),lessThan(abs(dir),vec3(1e-7)));
    vec3 a = -start/safeDir, b = (1.0-start)/safeDir;
    vec3 lower = min(a,b), upper = max(a,b);
    float entry = max(lower.x,max(lower.y,lower.z)), exitAt = min(upper.x,min(upper.y,upper.z));
    float stepSize = 0.62 / extent().x;
    float noise = jitter(floor(vec2(gl_FragCoord.x, gl_FragCoord.y)));
    vec3 col = vec3(0);
    float transmittance = 1.0;
    for (float t = entry + noise*stepSize; t < exitAt && transmittance > 0.008; t += stepSize) {
        vec3 p = start + dir*t;
        vec2 m = textureLod(dye,p,0.0).xy;
        if (view == 1u) m.y = 0.0;
        if (view == 2u) m.x = 0.0;
        if (m.x+m.y < 0.0008) continue;
        m *= smoothstep(vec2(0.006),vec2(0.086),m);
        float total = m.x+m.y;
        if (total < 0.00008) continue;
        vec2 depth = textureLod(shadow,p,0.0).rg;
        vec3 pigment = (m.x*amber + m.y*cyan) / total;
        float opacity = 1.0 - exp(-total * stepSize * 204.0);
        vec3 light = vec3(0.016,0.017,0.019) + vec3(3.18,2.93,2.66)*exp(-1.48*depth.x)
                   + vec3(0.56,0.65,0.84)*exp(-1.33*depth.y);
        vec3 tint = vec3(0.39,0.52,0.61)*exp(-1.23*depth.y);
        col += transmittance * opacity * (light * pigment + tint * sqrt(pigment));
        transmittance *= 1.0 - opacity;
    }
    vec3 bg = mix(vec3(0.002,0.005,0.012),vec3(0.009,0.023,0.044),
                  max(0.0,1.0-length(clip*vec2(1.6,2.4))));
    col += transmittance * bg;
    vec3 displayRGB = sqrt(col/(0.88+0.55*col)) + (noise-0.5)/255.0;
    return cubey_srgb_to_linear(clamp(displayRGB,vec3(0.0),vec3(1.0)));
}
void main() {
    vec2 size = pc.outputSize.xy;
    vec2 clip = (screen-0.5) * size / min(size.x,size.y*16.0/9.0);
    uint view = pc.stepInfo.y;
    outColor = vec4((view == 3u || view == 4u) ? section(clip,view) : renderVolume(clip,view),1.0);
}
