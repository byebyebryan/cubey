// Ordinary Fire and Explosion pipelines compile without the study controls.
// Literal unit width preserves the shipping backtrace arithmetic on the GPU.
#ifndef PYRO_DOMAIN_STUDY
#undef PYRO_DOMAIN_WIDTH
#define PYRO_DOMAIN_WIDTH 1.0
#endif

// Simulation sources, camera rays, obstacles and fades are expressed in world units.
vec3 pyro_domain_size() {
    return vec3(PYRO_DOMAIN_WIDTH, PYRO_DOMAIN_HEIGHT, PYRO_DOMAIN_WIDTH);
}

vec3 pyro_domain_min() {
    float low = (1.0 - PYRO_DOMAIN_WIDTH) * 0.5;
    return vec3(low, 0.0, low);
}

vec3 pyro_domain_max() {
    return pyro_domain_min() + pyro_domain_size();
}

vec3 pyro_world_to_uvw(vec3 world) {
    return (world - pyro_domain_min()) / pyro_domain_size();
}

vec3 pyro_cell_world(ivec3 cell, ivec3 grid_size) {
    vec3 center = vec3(cell) + vec3(0.5);
    if (PYRO_DOMAIN_WIDTH == 1.0) {
        return (center / vec3(grid_size)) * vec3(1.0, PYRO_DOMAIN_HEIGHT, 1.0);
    }
    // At matched h the original cells and their widened counterparts land on
    // identical world coordinates, including the seed for source and shadow noise.
    return pyro_domain_min() + center * (pyro_domain_size() / vec3(grid_size));
}

float pyro_lateral_distance(vec3 position) {
    vec2 low = position.xz - pyro_domain_min().xz;
    vec2 high = pyro_domain_max().xz - position.xz;
    return min(min(low.x, high.x), min(low.y, high.y));
}

float pyro_wall_distance(vec3 position) {
    // The tall column vents at its top. The cube damps both horizontal faces.
    float vertical = PYRO_DOMAIN_HEIGHT > 1.0 ? position.y : min(position.y, 1.0 - position.y);
    return min(vertical, pyro_lateral_distance(position));
}

float pyro_optical_edge_distance(vec3 position, bool bypass_lateral_fade) {
    float vertical = min(position.y, PYRO_DOMAIN_HEIGHT - position.y);
    return bypass_lateral_fade ? vertical : min(vertical, pyro_lateral_distance(position));
}
