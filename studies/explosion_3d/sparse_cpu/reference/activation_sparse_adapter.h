#pragma once

// Original-type entry point for a combined scratch runner or controller
// comparison. The production ActivationPlan and all inputs keep their existing
// types; only the planner function name opts into this candidate.
#include "activation.h"
#include "activation_sparse.h"

namespace explosion_world_material {

[[nodiscard]] inline ActivationPlan
build_activation_sparse(const Config& config, std::span<const FineSummary> fine_summaries,
                        std::span<const AirSummary> air_summaries,
                        std::span<const QuietAge> previous_quiet_ages,
                        std::span<const Source> sources) {
    return explosion_world_material_sparse::build_activation(config, fine_summaries, air_summaries,
                                                             previous_quiet_ages, sources);
}

} // namespace explosion_world_material
