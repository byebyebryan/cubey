#include "gas.glsl"
// Keep in the order of the Volume enum. Sampling is trilinear with clamped
// edges. The projection below uses integer samples of this same velocity.
layout(binding=0) uniform sampler3D velocity;
layout(binding=1) uniform sampler3D dye;
layout(binding=2) uniform sampler3D advectedVelocity;
layout(binding=3) uniform sampler3D advectedDye;
layout(binding=4) uniform sampler3D correctedVelocity;
layout(binding=5) uniform sampler3D correctedDye;
layout(binding=6) uniform sampler3D spin;
layout(binding=7) uniform sampler3D imbalance;
layout(binding=8) uniform sampler3D pressureA;
layout(binding=9) uniform sampler3D pressureB;
layout(binding=10) uniform sampler3D shadow;

const ivec3 X = ivec3(1,0,0), Y = ivec3(0,1,0), Z = ivec3(0,0,1);
vec3 extent() { return vec3(pc.grid.xyz); }
float timeNow() { return float(pc.stepInfo.x) / 30.0; }
float density(vec3 p) { return dot(textureLod(dye,p,0.0).xy, vec2(1.0)); }
vec4 readCell(sampler3D field, ivec3 p) {
    return texelFetch(field, clamp(p, ivec3(0), ivec3(pc.grid.xyz)-1), 0);
}
#ifndef RAYMARCH
layout(local_size_x=8, local_size_y=4, local_size_z=4) in;
vec3 normalizedCell() { return (vec3(gl_GlobalInvocationID) + 0.5) / extent(); }
vec3 trace(vec3 p, float direction) {
    vec3 v = textureLod(velocity,p,0.0).xyz;
    vec3 mid = p + 0.5 * direction * v / extent();
    return p + direction * textureLod(velocity,mid,0.0).xyz / extent();
}
#endif
