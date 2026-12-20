#pragma once

#include "gas_scene.h"

namespace cubey::projects::fluid::gas {
std::unique_ptr<Scene> make_smoke_3d(const std::filesystem::path& shaders);
} // namespace cubey::projects::fluid::gas
