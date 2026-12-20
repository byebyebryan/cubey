#pragma once

#include "gas_scene.h"

namespace cubey::projects::fluid::gas {
enum class Burner {
    Flame,
    Pulse
};
std::unique_ptr<Scene> make_gas_2d(Burner burner, const std::filesystem::path& shaders);
} // namespace cubey::projects::fluid::gas
