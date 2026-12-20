#pragma once

#include <cubey/render/texture.h>

namespace cubey::projects::fluid::common {

[[nodiscard]] inline render::Texture3DConfig volume_texture_config(VkExtent3D extent,
                                                                   VkFormat format, bool sampled) {
    return {
        .extent = extent,
        .format = format,
        .create_sampler = sampled,
        .sampler =
            {
                .address_mode = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
            },
    };
}

} // namespace cubey::projects::fluid::common
