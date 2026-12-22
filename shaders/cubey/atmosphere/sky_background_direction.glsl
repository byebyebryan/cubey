#ifndef CUBEY_SKY_BACKGROUND_DIRECTION_GLSL
#define CUBEY_SKY_BACKGROUND_DIRECTION_GLSL

// Backdrop policy only: never use this remapping for reflected radiance or IBL.
vec3 atmosphere_camera_up(vec3 ray_origin, vec3 planet_center) {
    vec3 up = ray_origin - planet_center;
    if (dot(up, up) <= 0.000001) return vec3(0.0, 1.0, 0.0);
    return normalize(up);
}
float sky_background_horizon_visibility(vec3 direction, vec3 ray_origin, vec3 planet_center) {
    return smoothstep(0.0, 0.080, dot(direction, atmosphere_camera_up(ray_origin, planet_center)));
}
vec3 horizon_direction_for_up(vec3 direction, vec3 local_up) {
    vec3 horizon = direction - local_up * dot(direction, local_up);
    float length_squared = dot(horizon, horizon);
    if (length_squared > 0.00000001) return horizon * inversesqrt(length_squared);
    vec3 fallback_axis = abs(local_up.y) < 0.95 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0);
    return normalize(cross(fallback_axis, local_up));
}
vec3 sky_background_sample_direction(vec3 ray_direction, vec3 ray_origin, vec3 planet_center) {
    vec3 local_up = atmosphere_camera_up(ray_origin, planet_center);
    float ray_up = dot(ray_direction, local_up);
    vec3 horizon_direction = horizon_direction_for_up(ray_direction, local_up);
    float mirrored_up = max(abs(ray_up), 0.022);
    vec3 mirrored_direction = normalize(horizon_direction + local_up * mirrored_up);
    float horizon_blend = 1.0 - smoothstep(0.0, 0.080, ray_up);
    return normalize(mix(ray_direction, mirrored_direction, horizon_blend));
}

// Round the fold at the horizon so a thin strip of sky isn't repeated across
// the middle of a shot. Recover the true elevation near the poles, where the
// horizontal direction is undefined.
vec3 soft_sky_background_direction(vec3 direction, vec3 origin, vec3 center, float softness) {
    vec3 up = atmosphere_camera_up(origin, center);
    float h = dot(direction, up);
    vec3 horizontal = direction - h * up;
    float slope = sqrt(h * h + softness * softness);
    float height = mix(length(horizontal) * slope, abs(h), smoothstep(0.65, 0.95, abs(h)));
    return normalize(horizontal + height * up);
}
#endif
