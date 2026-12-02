layout(push_constant) uniform SimulationParams {
    vec4 grid_dt_time;
    vec4 decay_force;
    vec4 options;
    vec4 shadow_options;
    // Ignition temperature, mode-specific rate, fire heat output, fire soot yield.
    // The rate is fire burn or explosion hot-smoke expansion, according to mode.
    vec4 reaction_options;
    vec4 shaping_options;
    vec4 obstacle_options;
    uint fire_burner;
    float domain_width;
    uint no_lateral_render_fade;
    float optical_step;
} params;

#ifdef PYRO_SPLIT_FLOW_DOMAIN
// The Fire study keeps the material box at unit width. The existing width
// slot carries the independent airflow width for these compute pipelines.
#define PYRO_DOMAIN_WIDTH 1.0
#define PYRO_AIRFLOW_WIDTH params.domain_width
#else
#define PYRO_DOMAIN_WIDTH params.domain_width
#endif
#define PYRO_DOMAIN_HEIGHT params.obstacle_options.w
#include "pyro_3d_domain.glsl"

#ifdef PYRO_SPLIT_FLOW_DOMAIN
vec3 pyro_airflow_domain_size() {
    return vec3(PYRO_AIRFLOW_WIDTH, PYRO_DOMAIN_HEIGHT, PYRO_AIRFLOW_WIDTH);
}

vec3 pyro_airflow_cell_world(ivec3 cell, ivec3 size) {
    if (PYRO_AIRFLOW_WIDTH == 1.0) {
        return pyro_cell_world(cell, size);
    }
    float low = (1.0 - PYRO_AIRFLOW_WIDTH) * 0.5;
    return vec3(low, 0.0, low) +
           (vec3(cell) + vec3(0.5)) * (pyro_airflow_domain_size() / vec3(size));
}

float pyro_airflow_wall_distance(vec3 position) {
    if (PYRO_AIRFLOW_WIDTH == 1.0) {
        return pyro_wall_distance(position);
    }
    vec2 sides = vec2(PYRO_AIRFLOW_WIDTH * 0.5) - abs(position.xz - vec2(0.5));
    float vertical = PYRO_DOMAIN_HEIGHT > 1.0 ? position.y : min(position.y, 1.0 - position.y);
    return min(vertical, min(sides.x, sides.y));
}

vec3 pyro_material_to_airflow_uv(vec3 uv) {
    if (PYRO_AIRFLOW_WIDTH != 1.0) {
        uv.xz = (uv.xz - vec2(0.5)) / PYRO_AIRFLOW_WIDTH + vec2(0.5);
    }
    return uv;
}

vec3 pyro_airflow_to_material_uv(vec3 uv) {
    if (PYRO_AIRFLOW_WIDTH != 1.0) {
        uv.xz = (uv.xz - vec2(0.5)) * PYRO_AIRFLOW_WIDTH + vec2(0.5);
    }
    return uv;
}

// Both grids are centered, with two fine cells per flow cell and an integral
// coarse-cell margin. This is the flow coordinate of the first fine block.
ivec3 pyro_material_origin_in_airflow(ivec3 fine_size, ivec3 flow_size) {
    return (flow_size - fine_size / 2) / 2;
}
#else
#define PYRO_AIRFLOW_WIDTH PYRO_DOMAIN_WIDTH
#define pyro_airflow_domain_size pyro_domain_size
#define pyro_airflow_cell_world pyro_cell_world
#define pyro_airflow_wall_distance pyro_wall_distance
#define pyro_material_to_airflow_uv(uv) (uv)
#define pyro_airflow_to_material_uv(uv) (uv)
#endif
