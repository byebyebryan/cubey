    ivec2 cell = ivec2(floor(uv * vec2(width, height)));
    vec3 dye = clamp(sample_field(uv, width, height).dye.rgb, 0.0, 1.0);
    vec3 color = right
        ? cubey_srgb_to_linear(signed_scalar_color(curl_field.values[cell_index(cell, width, height)], 5.0))
        : cubey_srgb_to_linear(vec3(0.055, 0.085, 0.115)) + dye * 0.88;
