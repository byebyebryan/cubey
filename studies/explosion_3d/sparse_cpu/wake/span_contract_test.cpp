#include "../reference/activation_sparse.h"
#include "activation_spans.h"

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace bitset = explosion_world_material_sparse;
namespace spans = explosion_world_material_spans;
namespace world = explosion_world_material;

using world::ActivationPlan;
using world::AirSummary;
using world::Config;
using world::Error;
using world::Key;

void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

bool same_plan(const ActivationPlan& lhs, const ActivationPlan& rhs) {
    if (lhs.error != rhs.error || lhs.needed_fine != rhs.needed_fine ||
        lhs.needed_air != rhs.needed_air || lhs.source_bins.size() != rhs.source_bins.size() ||
        lhs.proposed_quiet_ages.size() != rhs.proposed_quiet_ages.size() ||
        lhs.candidate_source_bin_count != rhs.candidate_source_bin_count ||
        lhs.candidate_source_tile_tests != rhs.candidate_source_tile_tests ||
        lhs.source_bin_membership_count != rhs.source_bin_membership_count ||
        lhs.dropped_optical.dropped_fine_tile_count !=
            rhs.dropped_optical.dropped_fine_tile_count ||
        lhs.dropped_optical.dropped_channel_sum != rhs.dropped_optical.dropped_channel_sum ||
        lhs.dropped_optical.dropped_optical_mass != rhs.dropped_optical.dropped_optical_mass) {
        return false;
    }
    for (std::size_t i = 0; i < lhs.source_bins.size(); ++i) {
        if (lhs.source_bins[i].key != rhs.source_bins[i].key ||
            lhs.source_bins[i].source_indices != rhs.source_bins[i].source_indices) {
            return false;
        }
    }
    for (std::size_t i = 0; i < lhs.proposed_quiet_ages.size(); ++i) {
        if (lhs.proposed_quiet_ages[i].key != rhs.proposed_quiet_ages[i].key ||
            lhs.proposed_quiet_ages[i].steps != rhs.proposed_quiet_ages[i].steps) {
            return false;
        }
    }
    return true;
}

Config wake_config() {
    Config config;
    config.fine_threshold = 0.5F;
    config.air_threshold = 0.1F;
    config.quiet_steps = 0;
    config.transport_dt = 1.0F;
    config.air_spacing = 1.0F;
    config.air_cells_per_tile = 1;
    config.air_apron = 1;
    return config;
}

AirSummary wake(Key key, float speed = 0.11F) {
    return AirSummary{key, {0.0F, 0.0F, 0.0F, speed}};
}

void compare(const Config& config, const std::vector<AirSummary>& air) {
    const ActivationPlan expected = bitset::build_activation(config, {}, air, {}, {});
    const ActivationPlan actual = world::build_activation_spans(config, {}, air, {}, {});
    require(same_plan(expected, actual), "bitset and merged-span activation plans differ");
}

bool test_signed_order_overlap_odd_radius_and_floor() {
    const Config config = wake_config();
    // speed 0.1 produces ceil(2.2) == odd radius 3. The first three z cubes
    // overlap or touch into one exact interval; z=8 stays as a second span.
    const std::vector<AirSummary> air{
        wake({-4, 0, 8}), wake({-4, 0, -7}), wake({120000, 3, -90000}),
        wake({-4, 0, -12}), wake({-4, 0, -3}), wake({50, -1, 0})};
    compare(config, air);
    const ActivationPlan plan = world::build_activation_spans(config, {}, air, {}, {});
    require(bool(plan), "signed/overlap plan should build");
    require(std::all_of(plan.needed_air.begin(), plan.needed_air.end(),
                        [](Key key) { return key.y >= 0; }),
            "velocity wake must retain the y floor");
    require(std::binary_search(plan.needed_air.begin(), plan.needed_air.end(), Key{-7, 0, -15}),
            "odd-radius wake must retain signed x and negative z extent");
    require(std::binary_search(plan.needed_air.begin(), plan.needed_air.end(),
                               Key{120003, 6, -90003}),
            "distant island must remain exact");
    require(!std::binary_search(plan.needed_air.begin(), plan.needed_air.end(), Key{50, 0, 0}),
            "negative-y velocity seed must not contribute a wake");
    return true;
}

bool test_finite_clipping() {
    Config config = wake_config();
    config.finite = world::Box{{-2, 0, -5}, {3, 3, 2}};
    config.max_generated_tiles = 1000;
    const std::vector<AirSummary> air{
        wake({0, 0, 1}), wake({0, 0, -2}), wake({0, 0, 0})};
    compare(config, air);
    const ActivationPlan plan = world::build_activation_spans(config, {}, air, {}, {});
    require(bool(plan) && plan.needed_air.size() == 6U * 4U * 8U,
            "finite clipping must retain the exact clipped merged wake volume");
    require(plan.needed_air.front() == Key{-2, 0, -5} &&
                plan.needed_air.back() == Key{3, 3, 2},
            "finite clipping must retain its exact signed bounds");
    return true;
}

bool test_capacity_and_error_precedence() {
    Config config = wake_config();
    config.max_generated_tiles = 10;
    const AirSummary normal = wake({0, 0, 0});
    const AirSummary overflow = wake({std::numeric_limits<std::int32_t>::max(), 0, 0});

    const std::vector<AirSummary> capacity_then_overflow{normal, overflow};
    const ActivationPlan early_capacity_bitset =
        bitset::build_activation(config, {}, capacity_then_overflow, {}, {});
    const ActivationPlan early_capacity_spans =
        world::build_activation_spans(config, {}, capacity_then_overflow, {}, {});
    require(early_capacity_bitset.error == Error::EnumerationLimitExceeded &&
                early_capacity_spans.error == early_capacity_bitset.error &&
                same_plan(early_capacity_bitset, early_capacity_spans),
            "early capacity error must keep precedence over later key overflow");

    const std::vector<AirSummary> overflow_then_capacity{overflow, normal};
    const ActivationPlan early_overflow_bitset =
        bitset::build_activation(config, {}, overflow_then_capacity, {}, {});
    const ActivationPlan early_overflow_spans =
        world::build_activation_spans(config, {}, overflow_then_capacity, {}, {});
    require(early_overflow_bitset.error == Error::KeyRangeOverflow &&
                early_overflow_spans.error == early_overflow_bitset.error &&
                same_plan(early_overflow_bitset, early_overflow_spans),
            "early key overflow must keep precedence over later capacity failure");

    const std::vector<AirSummary> capacity_only{normal};
    compare(config, capacity_only);
    const ActivationPlan capped = world::build_activation_spans(config, {}, capacity_only, {}, {});
    require(capped.error == Error::EnumerationLimitExceeded,
            "span insertion must report the same generated-capacity failure");
    return true;
}

int main() {
    try {
        const bool signed_order_overlap = test_signed_order_overlap_odd_radius_and_floor();
        const bool finite_clipping = test_finite_clipping();
        const bool capacity_precedence = test_capacity_and_error_precedence();
        std::cout << "{\"signed_order_overlap_odd_radius_floor\":"
                  << (signed_order_overlap ? "true" : "false")
                  << ",\"finite_clipping\":" << (finite_clipping ? "true" : "false")
                  << ",\"capacity_and_error_precedence\":"
                  << (capacity_precedence ? "true" : "false") << "}\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "span fixtures failed: " << error.what() << '\n';
        return 1;
    }
}
