// Appended to the native render shader declarations and sampling functions.
float projected_divergence(vec2 uv, uint width, uint height) {
    ivec2 position = ivec2(floor(uv * vec2(width, height)));
    if (any(lessThanEqual(position, ivec2(0))) ||
        any(greaterThanEqual(position, ivec2(width, height) - 1))) {
        return 0.0;
    }
    float left = render_field.cells[cell_index(position - ivec2(1, 0), width, height)].velocity.x;
    float right = render_field.cells[cell_index(position + ivec2(1, 0), width, height)].velocity.x;
    float top = render_field.cells[cell_index(position - ivec2(0, 1), width, height)].velocity.y;
    float bottom = render_field.cells[cell_index(position + ivec2(0, 1), width, height)].velocity.y;
    return 0.5 * ((right - left) + (bottom - top));
}

float segment_distance(vec2 point, vec2 start, vec2 end) {
    vec2 line = end - start;
    float along = clamp(dot(point - start, line) / dot(line, line), 0.0, 1.0);
    return length(point - (start + along * line));
}

float velocity_arrow(vec2 uv, uint width, uint height) {
    const float spacing = 12.0;
    vec2 center = (floor(uv * spacing) + 0.5) / spacing;
    vec2 velocity = sample_field(center, width, height).velocity.xy;
    float speed = length(velocity);
    if (speed < 0.035) {
        return 0.0;
    }
    vec2 direction = velocity / speed;
    vec2 cross_direction = vec2(-direction.y, direction.x);
    float extent = mix(0.12, 0.42, clamp(speed / 2.4, 0.0, 1.0));
    vec2 point = (uv - center) * spacing;
    vec2 tip = direction * extent;
    vec2 head = tip - direction * 0.13;
    float distance_to_arrow = segment_distance(point, -tip, tip);
    distance_to_arrow = min(distance_to_arrow, segment_distance(point, tip, head + cross_direction * 0.09));
    distance_to_arrow = min(distance_to_arrow, segment_distance(point, tip, head - cross_direction * 0.09));
    return (1.0 - smoothstep(0.018, 0.044, distance_to_arrow)) * smoothstep(0.035, 0.12, speed);
}

void main() {
    const vec2 raster = frag_position * 0.5 + 0.5;
    const bool right = raster.x >= 0.5;
    const vec2 uv = vec2(0.255, 0.015) + vec2(fract(raster.x * 2.0), raster.y) * vec2(0.49, 0.88);
    const uint width = uint(params.grid_debug.x);
    const uint height = uint(params.grid_debug.y);
    const int debug_mode = int(params.grid_debug.z + 0.5);

    vec3 color;
    if (debug_mode == 2) {
        // Both panels use the same grid sample and fixed signed scale.
        ivec2 cell = ivec2(floor(uv * vec2(width, height)));
        float value = right ? projected_divergence(uv, width, height)
                            : divergence_field.values[cell_index(cell, width, height)];
        color = cubey_srgb_to_linear(signed_scalar_color(value, 8.0));
    } else {
        vec3 dye = clamp(sample_field(uv, width, height).dye.rgb, 0.0, 1.0);
        color = cubey_srgb_to_linear(vec3(0.055, 0.085, 0.115)) + dye * (right ? 0.40 : 0.88);
        if (right) {
            color = mix(color, vec3(0.96, 0.93, 0.80), velocity_arrow(uv, width, height));
        }
    }
    float ring = 1.0 - smoothstep(0.001, 0.0034, abs(length(uv - vec2(0.5, 0.76)) - 0.042));
    color = mix(color, vec3(0.82, 0.88, 0.94), ring * 0.68);
    if (abs(raster.x - 0.5) < 0.0011) {
        color = vec3(0.10, 0.13, 0.16);
    }
    out_color = vec4(clamp(color, 0.0, 1.0), 1.0);
}
