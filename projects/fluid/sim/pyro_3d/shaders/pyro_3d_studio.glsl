#ifndef CUBEY_PYRO_3D_STUDIO_GLSL
#define CUBEY_PYRO_3D_STUDIO_GLSL

// A broad glow behind the soot and a dark base behind the flame. UV points up.
vec3 pyro_studio_radiance(vec2 uv, float exposure, float lift) {
    vec2 offset = uv - vec2(0.48, 0.64);
    vec2 radius = offset * vec2(2.75, 1.66);
    float glow = exp(-dot(radius, radius));
    vec3 color = mix(vec3(0.058, 0.082, 0.124), vec3(0.300, 0.399, 0.487),
                     smoothstep(0.0, 0.97, uv.y));
    color += vec3(0.315, 0.290, 0.256) * glow;
    color -= vec3(0.030, 0.026, 0.025) * smoothstep(0.28, 0.68, abs(offset.x));

    // Undo the display curve before compositing through the medium. Automatic
    // exposure can then follow the sky without washing out the studio palette.
    vec3 linear = cubey_srgb_to_linear(color);
    return -log(1.0 - linear) * exp2(2.0 * (lift - 0.42) - exposure);
}

#endif
