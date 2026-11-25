#pragma once

#include "activation.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <span>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace explosion_world_material_sparse {

using Key = explosion_world_material::Key;
using Source = explosion_world_material::Source;
using FineSummary = explosion_world_material::FineSummary;
using AirSummary = explosion_world_material::AirSummary;
using QuietAge = explosion_world_material::QuietAge;
using Box = explosion_world_material::Box;
using Config = explosion_world_material::Config;
using Error = explosion_world_material::Error;
using SourceBin = explosion_world_material::SourceBin;
using DroppedOpticalMetrics = explosion_world_material::DroppedOpticalMetrics;
using ActivationPlan = explosion_world_material::ActivationPlan;
using explosion_world_material::error_name;

namespace detail {

[[nodiscard]] inline bool in_box(Key key, const Box& box) noexcept;
[[nodiscard]] inline bool representable_key(std::int64_t x, std::int64_t y,
                                            std::int64_t z) noexcept;
[[nodiscard]] inline bool allowed_key(Key key, const Config& config) noexcept;

// Sparse 8x8x8 key chunks keep spatially overlapping cube wakes compact.
// Each x/y row stores its eight z keys in one byte, so adding an entire cube
// needs one row-mask OR per x/y row instead of one ordered-map insertion per
// candidate key. The final key list is explicitly sorted for the public plan.
class ChunkKeySet {
  public:
    explicit ChunkKeySet(const Config& config) : config_(config) {}

    [[nodiscard]] std::size_t size() const noexcept {
        return size_;
    }

    [[nodiscard]] bool contains(Key key) const noexcept {
        const Key chunk_key = chunk_for(key);
        const auto found = chunk_indices_.find(chunk_key);
        if (found == chunk_indices_.end())
            return false;
        const unsigned x = local_for(key.x);
        const unsigned y = local_for(key.y);
        const unsigned z = local_for(key.z);
        return (chunks_[found->second].rows[x * 8U + y] & static_cast<std::uint8_t>(1U << z)) != 0;
    }

    void insert(Key key) {
        if (!allowed_key(key, config_))
            return;
        add_z_range(key.x, key.y, key.z, key.z);
    }

    void add_cube(Key center, std::uint32_t radius) {
        const std::int64_t r = radius;
        const std::int64_t min_x = std::int64_t(center.x) - r;
        const std::int64_t max_x = std::int64_t(center.x) + r;
        const std::int64_t min_y = std::max<std::int64_t>(0, std::int64_t(center.y) - r);
        const std::int64_t max_y = std::int64_t(center.y) + r;
        const std::int64_t min_z = std::int64_t(center.z) - r;
        const std::int64_t max_z = std::int64_t(center.z) + r;
        if (!representable_key(min_x, min_y, min_z) || !representable_key(max_x, max_y, max_z)) {
            throw Error::KeyRangeOverflow;
        }

        std::int64_t clipped_min_x = min_x;
        std::int64_t clipped_max_x = max_x;
        std::int64_t clipped_min_y = min_y;
        std::int64_t clipped_max_y = max_y;
        std::int64_t clipped_min_z = min_z;
        std::int64_t clipped_max_z = max_z;
        if (config_.finite) {
            clipped_min_x = std::max(clipped_min_x, std::int64_t(config_.finite->lo.x));
            clipped_max_x = std::min(clipped_max_x, std::int64_t(config_.finite->hi.x));
            clipped_min_y = std::max(clipped_min_y, std::int64_t(config_.finite->lo.y));
            clipped_max_y = std::min(clipped_max_y, std::int64_t(config_.finite->hi.y));
            clipped_min_z = std::max(clipped_min_z, std::int64_t(config_.finite->lo.z));
            clipped_max_z = std::min(clipped_max_z, std::int64_t(config_.finite->hi.z));
        }
        if (clipped_min_x > clipped_max_x || clipped_min_y > clipped_max_y ||
            clipped_min_z > clipped_max_z) {
            return;
        }

        for (std::int64_t x = clipped_min_x; x <= clipped_max_x; ++x) {
            for (std::int64_t y = clipped_min_y; y <= clipped_max_y; ++y) {
                add_z_range(static_cast<std::int32_t>(x), static_cast<std::int32_t>(y),
                            clipped_min_z, clipped_max_z);
            }
        }
    }

    [[nodiscard]] std::vector<Key> sorted_keys() const {
        std::vector<Key> result;
        result.reserve(size_);
        for (const Chunk& chunk : chunks_) {
            const std::int64_t base_x = std::int64_t(chunk.key.x) * 8;
            const std::int64_t base_y = std::int64_t(chunk.key.y) * 8;
            const std::int64_t base_z = std::int64_t(chunk.key.z) * 8;
            for (unsigned x = 0; x < 8; ++x) {
                for (unsigned y = 0; y < 8; ++y) {
                    std::uint8_t mask = chunk.rows[x * 8U + y];
                    while (mask != 0) {
                        const unsigned z = std::countr_zero(static_cast<unsigned>(mask));
                        result.push_back(Key{static_cast<std::int32_t>(base_x + x),
                                             static_cast<std::int32_t>(base_y + y),
                                             static_cast<std::int32_t>(base_z + z)});
                        mask =
                            static_cast<std::uint8_t>(mask & static_cast<std::uint8_t>(mask - 1U));
                    }
                }
            }
        }
        std::sort(result.begin(), result.end());
        return result;
    }

  private:
    struct Chunk {
        Key key{};
        std::array<std::uint8_t, 64> rows{};
    };

    struct KeyHash {
        [[nodiscard]] std::size_t operator()(Key key) const noexcept {
            std::uint64_t value = 0x9e3779b97f4a7c15ULL;
            for (std::int32_t component : {key.x, key.y, key.z}) {
                std::uint64_t lane = static_cast<std::uint32_t>(component);
                lane += 0x9e3779b97f4a7c15ULL;
                lane = (lane ^ (lane >> 30U)) * 0xbf58476d1ce4e5b9ULL;
                lane = (lane ^ (lane >> 27U)) * 0x94d049bb133111ebULL;
                lane ^= lane >> 31U;
                value ^= lane + 0x9e3779b97f4a7c15ULL + (value << 6U) + (value >> 2U);
            }
            return static_cast<std::size_t>(value);
        }
    };

    [[nodiscard]] static std::int64_t floor_div8(std::int64_t value) noexcept {
        std::int64_t quotient = value / 8;
        if (value % 8 < 0)
            --quotient;
        return quotient;
    }

    [[nodiscard]] static unsigned local_for(std::int32_t value) noexcept {
        const std::int64_t wide = value;
        return static_cast<unsigned>(wide - floor_div8(wide) * 8);
    }

    [[nodiscard]] static Key chunk_for(Key key) noexcept {
        return Key{static_cast<std::int32_t>(floor_div8(key.x)),
                   static_cast<std::int32_t>(floor_div8(key.y)),
                   static_cast<std::int32_t>(floor_div8(key.z))};
    }

    [[nodiscard]] std::size_t chunk_index(Key key) {
        const auto [found, inserted] = chunk_indices_.try_emplace(key, chunks_.size());
        if (inserted)
            chunks_.push_back(Chunk{key, {}});
        return found->second;
    }

    void add_z_range(std::int32_t x, std::int32_t y, std::int64_t z_min, std::int64_t z_max) {
        const std::int64_t chunk_x = floor_div8(x);
        const std::int64_t chunk_y = floor_div8(y);
        const unsigned local_x = local_for(x);
        const unsigned local_y = local_for(y);
        std::int64_t z = z_min;
        while (z <= z_max) {
            const std::int64_t chunk_z = floor_div8(z);
            const std::int64_t base_z = chunk_z * 8;
            const std::int64_t segment_max = std::min(z_max, base_z + 7);
            const unsigned local_min = static_cast<unsigned>(z - base_z);
            const unsigned local_max = static_cast<unsigned>(segment_max - base_z);
            const unsigned low_mask = 0xffU << local_min;
            const unsigned high_mask = (1U << (local_max + 1U)) - 1U;
            const auto mask = static_cast<std::uint8_t>(low_mask & high_mask);
            const Key chunk_key{static_cast<std::int32_t>(chunk_x),
                                static_cast<std::int32_t>(chunk_y),
                                static_cast<std::int32_t>(chunk_z)};
            Chunk& chunk = chunks_[chunk_index(chunk_key)];
            auto& row = chunk.rows[local_x * 8U + local_y];
            const auto added = static_cast<std::uint8_t>(mask & static_cast<std::uint8_t>(~row));
            const std::size_t added_count = std::popcount(static_cast<unsigned>(added));
            if (added_count > config_.max_generated_tiles - size_) {
                throw Error::EnumerationLimitExceeded;
            }
            row = static_cast<std::uint8_t>(row | mask);
            size_ += added_count;
            z = segment_max + 1;
        }
    }

    const Config& config_;
    std::unordered_map<Key, std::size_t, KeyHash> chunk_indices_;
    std::vector<Chunk> chunks_;
    std::size_t size_{};
};

[[nodiscard]] inline bool finite_nonnegative(float value) noexcept {
    return std::isfinite(value) && value >= 0.0F;
}

[[nodiscard]] inline bool valid_box(const Box& box) noexcept {
    return box.lo.x <= box.hi.x && box.lo.y <= box.hi.y && box.lo.z <= box.hi.z;
}

[[nodiscard]] inline bool in_box(Key key, const Box& box) noexcept {
    return key.x >= box.lo.x && key.x <= box.hi.x && key.y >= box.lo.y && key.y <= box.hi.y &&
           key.z >= box.lo.z && key.z <= box.hi.z;
}

[[nodiscard]] inline bool representable_key(std::int64_t x, std::int64_t y,
                                            std::int64_t z) noexcept {
    constexpr auto min = std::numeric_limits<std::int32_t>::min();
    constexpr auto max = std::numeric_limits<std::int32_t>::max();
    return x >= min && x <= max && y >= min && y <= max && z >= min && z <= max;
}

[[nodiscard]] inline bool allowed_key(Key key, const Config& config) noexcept {
    return key.y >= 0 && (!config.finite || in_box(key, *config.finite));
}

[[nodiscard]] inline double channel_max(const std::array<float, 4>& values) noexcept {
    double result = 0.0;
    for (float value : values)
        result = std::max(result, std::abs(double(value)));
    return result;
}

[[nodiscard]] inline bool source_positive(const Source& source) noexcept {
    for (std::size_t i = 0; i < 4; ++i) {
        if (source.velocity_strength[i] > 0.0F || source.material_amount[i] > 0.0F) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] inline double tile_extent(float spacing, std::uint32_t cells_per_tile) noexcept {
    return double(spacing) * double(cells_per_tile);
}

[[nodiscard]] inline bool finite_source(const Source& source,
                                        std::uint32_t fine_cells_per_tile) noexcept {
    for (float value : source.center_radius) {
        if (!std::isfinite(value))
            return false;
    }
    for (float value : source.velocity_strength) {
        if (!std::isfinite(value))
            return false;
    }
    for (float value : source.material_amount) {
        if (!std::isfinite(value))
            return false;
    }
    for (std::size_t axis = 0; axis < 3; ++axis) {
        if (source.center_radius[axis] < 0.0F ||
            source.center_radius[axis] >= float(fine_cells_per_tile)) {
            return false;
        }
    }
    return source.center_radius[3] >= 0.0F;
}

[[nodiscard]] inline bool validate_input(const Config& config, std::span<const FineSummary> fine,
                                         std::span<const AirSummary> air,
                                         std::span<const QuietAge> ages,
                                         std::span<const Source> sources, Error& error) {
    if (!finite_nonnegative(config.fine_threshold) || !finite_nonnegative(config.air_threshold) ||
        !finite_nonnegative(config.source_cutoff) || !finite_nonnegative(config.transport_dt) ||
        !finite_nonnegative(config.fine_spacing) || config.fine_spacing == 0.0F ||
        !finite_nonnegative(config.air_spacing) || config.air_spacing == 0.0F ||
        config.fine_cells_per_tile == 0 || config.air_cells_per_tile == 0 ||
        config.fine_min_apron == 0 || config.max_generated_tiles == 0 ||
        config.max_source_tile_tests == 0) {
        error = Error::InvalidConfig;
        return false;
    }
    if (config.finite && !valid_box(*config.finite)) {
        error = Error::InvalidFiniteBox;
        return false;
    }
    if (config.source_cutoff == 0.0F && !config.finite) {
        error = Error::MissingFiniteBoxForUnboundedSource;
        return false;
    }

    std::map<Key, bool> seen_fine;
    for (const FineSummary& summary : fine) {
        for (float value : summary.maximum) {
            if (!std::isfinite(value)) {
                error = Error::NonFiniteInput;
                return false;
            }
        }
        for (float value : summary.sum) {
            if (!std::isfinite(value)) {
                error = Error::NonFiniteInput;
                return false;
            }
        }
        if (!seen_fine.emplace(summary.key, true).second) {
            error = Error::DuplicateFineSummary;
            return false;
        }
    }

    std::map<Key, bool> seen_air;
    for (const AirSummary& summary : air) {
        for (float value : summary.maximum) {
            if (!finite_nonnegative(value)) {
                error = Error::NonFiniteInput;
                return false;
            }
        }
        if (!seen_air.emplace(summary.key, true).second) {
            error = Error::DuplicateAirSummary;
            return false;
        }
    }

    std::map<Key, bool> seen_ages;
    for (const QuietAge& age : ages) {
        if (!seen_ages.emplace(age.key, true).second) {
            error = Error::DuplicateQuietAge;
            return false;
        }
    }

    for (const Source& source : sources) {
        if (!finite_source(source, config.fine_cells_per_tile)) {
            error = Error::InvalidSource;
            return false;
        }
    }
    if (sources.size() > std::numeric_limits<std::uint32_t>::max()) {
        error = Error::EnumerationLimitExceeded;
        return false;
    }
    return true;
}

[[nodiscard]] inline std::uint32_t transport_radius(double speed, float dt, float spacing,
                                                    std::uint32_t cells_per_tile,
                                                    std::uint32_t min_apron) {
    const double cells =
        (2.0 * speed * double(dt) / double(spacing) + 2.0) / double(cells_per_tile);
    const double radius = std::max(double(min_apron), std::ceil(cells));
    if (!std::isfinite(radius) || radius > double(std::numeric_limits<std::uint32_t>::max())) {
        throw Error::EnumerationLimitExceeded;
    }
    return static_cast<std::uint32_t>(radius);
}

[[nodiscard]] inline std::int64_t checked_floor_tile(double value, double tile_extent) {
    const double tile = std::floor(value / tile_extent);
    if (!std::isfinite(tile) || tile < double(std::numeric_limits<std::int32_t>::min()) ||
        tile > double(std::numeric_limits<std::int32_t>::max())) {
        throw Error::KeyRangeOverflow;
    }
    return static_cast<std::int64_t>(tile);
}

[[nodiscard]] inline bool sphere_intersects_tile(double cx, double cy, double cz, double radius,
                                                 double extent, std::int64_t x, std::int64_t y,
                                                 std::int64_t z) noexcept {
    const std::array<double, 3> center{cx, cy, cz};
    const std::array<std::int64_t, 3> coordinate{x, y, z};
    double distance_squared = 0.0;
    for (std::size_t axis = 0; axis < 3; ++axis) {
        const double low = double(coordinate[axis]) * extent;
        const double high = low + extent;
        double delta = 0.0;
        if (center[axis] < low)
            delta = low - center[axis];
        else if (center[axis] > high)
            delta = center[axis] - high;
        distance_squared += delta * delta;
    }
    return distance_squared <= radius * radius;
}

inline void add_source_bins(std::map<Key, std::vector<std::uint32_t>>& bins,
                            std::span<const Source> sources, const Config& config,
                            std::uint64_t& candidate_tests, std::uint64_t& membership_count) {
    const double extent = tile_extent(config.fine_spacing, config.fine_cells_per_tile);
    std::size_t tests = 0;
    for (std::size_t index = 0; index < sources.size(); ++index) {
        const Source& source = sources[index];
        if (!source_positive(source))
            continue;
        const double cx = double(source.tile_seed[0]) * extent +
                          double(source.center_radius[0]) * config.fine_spacing;
        const double cy = double(source.tile_seed[1]) * extent +
                          double(source.center_radius[1]) * config.fine_spacing;
        const double cz = double(source.tile_seed[2]) * extent +
                          double(source.center_radius[2]) * config.fine_spacing;
        if (config.source_cutoff == 0.0F) {
            const Box& box = *config.finite;
            const std::int64_t y_start = std::max<std::int64_t>(0, box.lo.y);
            const std::uint64_t nx = std::uint64_t(std::int64_t(box.hi.x) - box.lo.x) + 1;
            const std::uint64_t ny =
                y_start > box.hi.y ? 0 : std::uint64_t(std::int64_t(box.hi.y) - y_start) + 1;
            const std::uint64_t nz = std::uint64_t(std::int64_t(box.hi.z) - box.lo.z) + 1;
            if (ny != 0 && nx > std::numeric_limits<std::uint64_t>::max() / ny) {
                throw Error::EnumerationLimitExceeded;
            }
            const std::uint64_t nxy = nx * ny;
            if (nz != 0 && nxy > std::numeric_limits<std::uint64_t>::max() / nz) {
                throw Error::EnumerationLimitExceeded;
            }
            const std::uint64_t count = nxy * nz;
            if (count > config.max_source_tile_tests ||
                tests > config.max_source_tile_tests - std::size_t(count)) {
                throw Error::EnumerationLimitExceeded;
            }
            tests += std::size_t(count);
            candidate_tests += count;
            for (std::int64_t x = box.lo.x; x <= box.hi.x; ++x) {
                for (std::int64_t y = y_start; y <= box.hi.y; ++y) {
                    for (std::int64_t z = box.lo.z; z <= box.hi.z; ++z) {
                        Key key{static_cast<std::int32_t>(x), static_cast<std::int32_t>(y),
                                static_cast<std::int32_t>(z)};
                        bins[key].push_back(static_cast<std::uint32_t>(index));
                        ++membership_count;
                        if (bins.size() > config.max_generated_tiles) {
                            throw Error::EnumerationLimitExceeded;
                        }
                    }
                }
            }
            continue;
        }

        const double radius = double(config.source_cutoff) * double(source.center_radius[3]);
        std::int64_t min_x = checked_floor_tile(cx - radius, extent);
        std::int64_t max_x = checked_floor_tile(cx + radius, extent);
        std::int64_t min_y = checked_floor_tile(cy - radius, extent);
        std::int64_t max_y = checked_floor_tile(cy + radius, extent);
        std::int64_t min_z = checked_floor_tile(cz - radius, extent);
        std::int64_t max_z = checked_floor_tile(cz + radius, extent);
        if (config.finite) {
            min_x = std::max(min_x, std::int64_t(config.finite->lo.x));
            max_x = std::min(max_x, std::int64_t(config.finite->hi.x));
            min_y = std::max(min_y, std::int64_t(config.finite->lo.y));
            max_y = std::min(max_y, std::int64_t(config.finite->hi.y));
            min_z = std::max(min_z, std::int64_t(config.finite->lo.z));
            max_z = std::min(max_z, std::int64_t(config.finite->hi.z));
        }
        min_y = std::max<std::int64_t>(0, min_y);
        if (min_x > max_x || min_y > max_y || min_z > max_z)
            continue;

        const std::uint64_t nx = std::uint64_t(max_x - min_x) + 1;
        const std::uint64_t ny = std::uint64_t(max_y - min_y) + 1;
        const std::uint64_t nz = std::uint64_t(max_z - min_z) + 1;
        if (ny != 0 && nx > std::numeric_limits<std::uint64_t>::max() / ny) {
            throw Error::EnumerationLimitExceeded;
        }
        const std::uint64_t nxy = nx * ny;
        if (nz != 0 && nxy > std::numeric_limits<std::uint64_t>::max() / nz) {
            throw Error::EnumerationLimitExceeded;
        }
        const std::uint64_t count = nxy * nz;
        if (count > config.max_source_tile_tests ||
            tests > config.max_source_tile_tests - std::size_t(count)) {
            throw Error::EnumerationLimitExceeded;
        }
        tests += std::size_t(count);
        candidate_tests += count;
        for (std::int64_t x = min_x; x <= max_x; ++x) {
            for (std::int64_t y = min_y; y <= max_y; ++y) {
                for (std::int64_t z = min_z; z <= max_z; ++z) {
                    if (!sphere_intersects_tile(cx, cy, cz, radius, extent, x, y, z)) {
                        continue;
                    }
                    const Key key{static_cast<std::int32_t>(x), static_cast<std::int32_t>(y),
                                  static_cast<std::int32_t>(z)};
                    bins[key].push_back(static_cast<std::uint32_t>(index));
                    ++membership_count;
                    if (bins.size() > config.max_generated_tiles) {
                        throw Error::EnumerationLimitExceeded;
                    }
                }
            }
        }
    }
}

} // namespace detail

// Build a proposal from committed readbacks. The function owns no state and
// never mutates caller data; the caller adopts the returned vectors only after
// the corresponding fine and air topology transactions are admitted.
[[nodiscard]] inline ActivationPlan build_activation(const Config& config,
                                                     std::span<const FineSummary> fine_summaries,
                                                     std::span<const AirSummary> air_summaries,
                                                     std::span<const QuietAge> previous_quiet_ages,
                                                     std::span<const Source> sources) {
    ActivationPlan plan;
    if (!detail::validate_input(config, fine_summaries, air_summaries, previous_quiet_ages, sources,
                                plan.error)) {
        return plan;
    }

    try {
        std::map<Key, const AirSummary*> air_by_key;
        std::map<Key, std::uint32_t> age_by_key;
        for (const AirSummary& summary : air_summaries) {
            air_by_key.emplace(summary.key, &summary);
        }
        for (const QuietAge& age : previous_quiet_ages) {
            age_by_key.emplace(age.key, age.steps);
        }

        std::map<Key, std::vector<std::uint32_t>> source_bins;
        detail::add_source_bins(source_bins, sources, config, plan.candidate_source_tile_tests,
                                plan.source_bin_membership_count);
        plan.candidate_source_bin_count = source_bins.size();

        std::map<Key, bool> fine_support;
        std::map<Key, std::uint32_t> next_ages;
        for (const FineSummary& summary : fine_summaries) {
            if (!detail::allowed_key(summary.key, config))
                continue;
            const double maximum = detail::channel_max(summary.maximum);
            auto previous_age = age_by_key.find(summary.key);
            if (maximum > double(config.fine_threshold)) {
                fine_support.emplace(summary.key, true);
                next_ages[summary.key] = 0;
            } else if (previous_age != age_by_key.end() &&
                       previous_age->second < config.quiet_steps) {
                // Only a previously committed support seed receives quiet grace.
                // Halo-only zero tiles do not acquire an invented age and therefore
                // cannot recursively grow the frontier on later steps.
                const std::uint32_t age = previous_age->second + 1;
                if (age <= config.quiet_steps) {
                    fine_support.emplace(summary.key, true);
                    next_ages[summary.key] = age;
                }
            }
        }

        // Sources are support seeds in their exact geometric bins. They reset the
        // proposed grace age for a tile even if it was quiet in the prior readback.
        for (const auto& [key, source_ids] : source_bins) {
            if (!source_ids.empty()) {
                fine_support.emplace(key, true);
                next_ages[key] = 0;
            }
        }

        detail::ChunkKeySet fine_needed(config);
        for (const auto& [key, ignored] : fine_support) {
            (void)ignored;
            double speed = 0.0;
            auto air = air_by_key.find(key);
            if (air != air_by_key.end())
                speed = double(air->second->maximum[3]);
            const std::uint32_t radius =
                detail::transport_radius(speed, config.transport_dt, config.fine_spacing,
                                         config.fine_cells_per_tile, config.fine_min_apron);
            fine_needed.add_cube(key, radius);
        }

        auto fine_needed_keys = fine_needed.sorted_keys();
        detail::ChunkKeySet air_needed(config);
        for (Key key : fine_needed_keys) {
            air_needed.insert(key);
        }

        // Material and source neighborhoods support coarse forcing. Halo-only
        // fine keys do not recursively create more material or air neighborhoods.
        for (const auto& [key, ignored] : fine_support) {
            (void)ignored;
            air_needed.add_cube(key, config.air_material_apron);
        }

        for (const AirSummary& summary : air_summaries) {
            if (!detail::allowed_key(summary.key, config))
                continue;
            const double speed = double(summary.maximum[3]);
            if (speed <= double(config.air_threshold))
                continue;
            const std::uint32_t radius =
                detail::transport_radius(speed, config.transport_dt, config.air_spacing,
                                         config.air_cells_per_tile, config.air_apron);
            air_needed.add_cube(summary.key, radius);
        }

        if (fine_needed.size() > config.max_generated_tiles ||
            air_needed.size() > config.max_generated_tiles) {
            throw Error::EnumerationLimitExceeded;
        }

        plan.needed_fine = std::move(fine_needed_keys);
        // A quiet field value inside another seed's halo remains resident and is
        // not reported as dropped. A value outside the proposed list is retired.
        for (const FineSummary& summary : fine_summaries) {
            if (fine_needed.contains(summary.key))
                continue;
            ++plan.dropped_optical.dropped_fine_tile_count;
            for (std::size_t channel = 0; channel < 4; ++channel) {
                plan.dropped_optical.dropped_channel_sum[channel] += double(summary.sum[channel]);
            }
            const double cell_volume = double(config.fine_spacing) * double(config.fine_spacing) *
                                       double(config.fine_spacing);
            plan.dropped_optical.dropped_optical_mass += double(summary.sum[0]) * cell_volume;
        }
        plan.needed_air = air_needed.sorted_keys();
        plan.source_bins.reserve(source_bins.size());
        for (auto& [key, source_ids] : source_bins) {
            plan.source_bins.push_back(SourceBin{key, std::move(source_ids)});
        }
        plan.proposed_quiet_ages.reserve(next_ages.size());
        for (const auto& [key, age] : next_ages) {
            plan.proposed_quiet_ages.push_back(QuietAge{key, age});
        }
    } catch (Error error) {
        plan = ActivationPlan{};
        plan.error = error;
    }

    return plan;
}

} // namespace explosion_world_material_sparse
