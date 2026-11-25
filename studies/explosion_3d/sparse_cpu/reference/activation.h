#pragma once

#include "topology.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace explosion_world_material {

using Key = world_air::Key;

struct alignas(16) Source {
  // xyz identify the source's fine tile. w is a stable source id.
  std::array<std::int32_t, 4> tile_seed{};
  // xyz are fine-cell offsets in [0, 8); w is the source radius r in world
  // units, used by the shader's bounded warp/tail calculation.
  std::array<float, 4> center_radius{};
  std::array<float, 4> velocity_strength{};
  std::array<float, 4> material_amount{};
};
static_assert(sizeof(Source) == 64);
static_assert(alignof(Source) == 16);
static_assert(offsetof(Source, tile_seed) == 0);
static_assert(offsetof(Source, center_radius) == 16);
static_assert(offsetof(Source, velocity_strength) == 32);
static_assert(offsetof(Source, material_amount) == 48);

struct FineSummary {
  Key key{};
  std::array<float, 4> maximum{};
  std::array<float, 4> sum{};
};

struct AirSummary {
  Key key{};
  // max abs x/y/z velocity and max vector length speed for this tile.
  std::array<float, 4> maximum{};
};

struct QuietAge {
  Key key{};
  std::uint32_t steps{};
  friend constexpr bool operator==(const QuietAge&, const QuietAge&) = default;
};

struct Box {
  Key lo{};
  Key hi{};
  friend constexpr bool operator==(const Box&, const Box&) = default;
};

struct Config {
  // `source_cutoff` is the unwarped shader radius multiplier. For a source
  // with radius r, the shader and binning use R = source_cutoff * r. A zero
  // cutoff means full reference enumeration and requires `finite`.
  float fine_threshold{0.0003F};
  float air_threshold{0.0001F};
  std::uint32_t quiet_steps{2};
  float source_cutoff{4.0F};
  float transport_dt{1.0F / 60.0F};
  std::uint32_t air_apron{1};
  std::optional<Box> finite{};

  float fine_spacing{1.0F / 256.0F};
  float air_spacing{1.0F / 128.0F};
  std::uint32_t fine_cells_per_tile{8};
  std::uint32_t air_cells_per_tile{4};
  std::uint32_t fine_min_apron{1};
  std::uint32_t air_material_apron{1};
// Hard guards keep malformed inputs from forcing an accidental dense walk.
  std::size_t max_generated_tiles{2'000'000};
  std::size_t max_source_tile_tests{8'000'000};
};

enum class Error {
  None,
  InvalidConfig,
  InvalidFiniteBox,
  MissingFiniteBoxForUnboundedSource,
  NonFiniteInput,
  InvalidSource,
  DuplicateFineSummary,
  DuplicateAirSummary,
  DuplicateQuietAge,
  KeyRangeOverflow,
  EnumerationLimitExceeded,
};

[[nodiscard]] constexpr std::string_view error_name(Error error) noexcept {
  switch (error) {
    case Error::None: return "none";
    case Error::InvalidConfig: return "invalid activation config";
    case Error::InvalidFiniteBox: return "invalid finite tile box";
    case Error::MissingFiniteBoxForUnboundedSource:
      return "zero source cutoff requires a finite box";
    case Error::NonFiniteInput: return "non-finite activation input";
    case Error::InvalidSource: return "invalid source record";
    case Error::DuplicateFineSummary: return "duplicate fine summary key";
    case Error::DuplicateAirSummary: return "duplicate air summary key";
    case Error::DuplicateQuietAge: return "duplicate quiet-age key";
    case Error::KeyRangeOverflow: return "signed tile key range overflow";
    case Error::EnumerationLimitExceeded:
      return "activation enumeration limit exceeded";
  }
  return "unknown activation error";
}

struct SourceBin {
  Key key{};
  // Indices into the caller's source span, sorted by authoring/input order.
  std::vector<std::uint32_t> source_indices;
};

struct DroppedOpticalMetrics {
  std::uint64_t dropped_fine_tile_count{};
  // Raw per-channel sums are retained so the scalar mass does not hide
  // heat/flame/fuel dropped with soot.
  std::array<double, 4> dropped_channel_sum{};
  // Integrated soot density: raw soot sum multiplied by one fine-cell volume.
  double dropped_optical_mass{};
};

struct ActivationPlan {
  Error error{Error::None};
  std::vector<Key> needed_fine;
  std::vector<Key> needed_air;
  std::vector<SourceBin> source_bins;
  std::vector<QuietAge> proposed_quiet_ages;
  std::uint64_t candidate_source_bin_count{};
  std::uint64_t candidate_source_tile_tests{};
  std::uint64_t source_bin_membership_count{};
  DroppedOpticalMetrics dropped_optical{};

  [[nodiscard]] explicit operator bool() const noexcept {
    return error == Error::None;
  }
};

namespace detail {

[[nodiscard]] inline bool finite_nonnegative(float value) noexcept {
  return std::isfinite(value) && value >= 0.0F;
}

[[nodiscard]] inline bool valid_box(const Box& box) noexcept {
  return box.lo.x <= box.hi.x && box.lo.y <= box.hi.y &&
         box.lo.z <= box.hi.z;
}

[[nodiscard]] inline bool in_box(Key key, const Box& box) noexcept {
  return key.x >= box.lo.x && key.x <= box.hi.x &&
         key.y >= box.lo.y && key.y <= box.hi.y &&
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
  for (float value : values) result = std::max(result, std::abs(double(value)));
  return result;
}

[[nodiscard]] inline bool source_positive(const Source& source) noexcept {
  for (std::size_t i = 0; i < 4; ++i) {
    if (source.velocity_strength[i] > 0.0F ||
        source.material_amount[i] > 0.0F) {
      return true;
    }
  }
  return false;
}

[[nodiscard]] inline double tile_extent(float spacing,
                                        std::uint32_t cells_per_tile) noexcept {
  return double(spacing) * double(cells_per_tile);
}

[[nodiscard]] inline bool finite_source(const Source& source,
                                        std::uint32_t fine_cells_per_tile) noexcept {
  for (float value : source.center_radius) {
    if (!std::isfinite(value)) return false;
  }
  for (float value : source.velocity_strength) {
    if (!std::isfinite(value)) return false;
  }
  for (float value : source.material_amount) {
    if (!std::isfinite(value)) return false;
  }
  for (std::size_t axis = 0; axis < 3; ++axis) {
    if (source.center_radius[axis] < 0.0F ||
        source.center_radius[axis] >= float(fine_cells_per_tile)) {
      return false;
    }
  }
  return source.center_radius[3] >= 0.0F;
}

[[nodiscard]] inline bool validate_input(const Config& config,
                                         std::span<const FineSummary> fine,
                                         std::span<const AirSummary> air,
                                         std::span<const QuietAge> ages,
                                         std::span<const Source> sources,
                                         Error& error) {
  if (!finite_nonnegative(config.fine_threshold) ||
      !finite_nonnegative(config.air_threshold) ||
      !finite_nonnegative(config.source_cutoff) ||
      !finite_nonnegative(config.transport_dt) ||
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

[[nodiscard]] inline std::uint32_t transport_radius(double speed,
                                                   float dt,
                                                   float spacing,
                                                   std::uint32_t cells_per_tile,
                                                   std::uint32_t min_apron) {
  const double cells = (2.0 * speed * double(dt) / double(spacing) + 2.0) /
                       double(cells_per_tile);
  const double radius = std::max(double(min_apron), std::ceil(cells));
  if (!std::isfinite(radius) ||
      radius > double(std::numeric_limits<std::uint32_t>::max())) {
    throw Error::EnumerationLimitExceeded;
  }
  return static_cast<std::uint32_t>(radius);
}

inline void insert_key(std::map<Key, bool>& keys, Key key,
                       const Config& config) {
  if (!allowed_key(key, config)) return;
  if (config.max_generated_tiles != 0 &&
      !keys.contains(key) && keys.size() >= config.max_generated_tiles) {
    throw Error::EnumerationLimitExceeded;
  }
  keys.emplace(key, true);
}

inline void add_cube(std::map<Key, bool>& target, Key center,
                     std::uint32_t radius, const Config& config) {
  const std::int64_t r = radius;
  const std::int64_t min_x = std::int64_t(center.x) - r;
  const std::int64_t max_x = std::int64_t(center.x) + r;
  const std::int64_t min_y = std::max<std::int64_t>(0, std::int64_t(center.y) - r);
  const std::int64_t max_y = std::int64_t(center.y) + r;
  const std::int64_t min_z = std::int64_t(center.z) - r;
  const std::int64_t max_z = std::int64_t(center.z) + r;
  if (!representable_key(min_x, min_y, min_z) ||
      !representable_key(max_x, max_y, max_z)) {
    throw Error::KeyRangeOverflow;
  }

  std::int64_t clipped_min_x = min_x;
  std::int64_t clipped_max_x = max_x;
  std::int64_t clipped_min_y = min_y;
  std::int64_t clipped_max_y = max_y;
  std::int64_t clipped_min_z = min_z;
  std::int64_t clipped_max_z = max_z;
  if (config.finite) {
    clipped_min_x = std::max(clipped_min_x, std::int64_t(config.finite->lo.x));
    clipped_max_x = std::min(clipped_max_x, std::int64_t(config.finite->hi.x));
    clipped_min_y = std::max(clipped_min_y, std::int64_t(config.finite->lo.y));
    clipped_max_y = std::min(clipped_max_y, std::int64_t(config.finite->hi.y));
    clipped_min_z = std::max(clipped_min_z, std::int64_t(config.finite->lo.z));
    clipped_max_z = std::min(clipped_max_z, std::int64_t(config.finite->hi.z));
  }
  if (clipped_min_x > clipped_max_x || clipped_min_y > clipped_max_y ||
      clipped_min_z > clipped_max_z) {
    return;
  }

  for (std::int64_t x = clipped_min_x; x <= clipped_max_x; ++x) {
    for (std::int64_t y = clipped_min_y; y <= clipped_max_y; ++y) {
      for (std::int64_t z = clipped_min_z; z <= clipped_max_z; ++z) {
        insert_key(target, Key{static_cast<std::int32_t>(x),
                               static_cast<std::int32_t>(y),
                               static_cast<std::int32_t>(z)}, config);
      }
    }
  }
}

[[nodiscard]] inline std::int64_t checked_floor_tile(double value,
                                                     double tile_extent) {
  const double tile = std::floor(value / tile_extent);
  if (!std::isfinite(tile) ||
      tile < double(std::numeric_limits<std::int32_t>::min()) ||
      tile > double(std::numeric_limits<std::int32_t>::max())) {
    throw Error::KeyRangeOverflow;
  }
  return static_cast<std::int64_t>(tile);
}

[[nodiscard]] inline bool sphere_intersects_tile(
    double cx, double cy, double cz, double radius, double extent,
    std::int64_t x, std::int64_t y, std::int64_t z) noexcept {
  const std::array<double, 3> center{cx, cy, cz};
  const std::array<std::int64_t, 3> coordinate{x, y, z};
  double distance_squared = 0.0;
  for (std::size_t axis = 0; axis < 3; ++axis) {
    const double low = double(coordinate[axis]) * extent;
    const double high = low + extent;
    double delta = 0.0;
    if (center[axis] < low) delta = low - center[axis];
    else if (center[axis] > high) delta = center[axis] - high;
    distance_squared += delta * delta;
  }
  return distance_squared <= radius * radius;
}

inline void add_source_bins(std::map<Key, std::vector<std::uint32_t>>& bins,
                            std::span<const Source> sources,
                            const Config& config,
                            std::uint64_t& candidate_tests,
                            std::uint64_t& membership_count) {
  const double extent = tile_extent(config.fine_spacing,
                                    config.fine_cells_per_tile);
  std::size_t tests = 0;
  for (std::size_t index = 0; index < sources.size(); ++index) {
    const Source& source = sources[index];
    if (!source_positive(source)) continue;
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
      const std::uint64_t ny = y_start > box.hi.y
                                   ? 0
                                   : std::uint64_t(std::int64_t(box.hi.y) - y_start) + 1;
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

    const double radius = double(config.source_cutoff) *
                          double(source.center_radius[3]);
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
    if (min_x > max_x || min_y > max_y || min_z > max_z) continue;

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
          const Key key{static_cast<std::int32_t>(x),
                        static_cast<std::int32_t>(y),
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

}  // namespace detail

// Build a proposal from committed readbacks. The function owns no state and
// never mutates caller data; the caller adopts the returned vectors only after
// the corresponding fine and air topology transactions are admitted.
[[nodiscard]] inline ActivationPlan build_activation(
    const Config& config, std::span<const FineSummary> fine_summaries,
    std::span<const AirSummary> air_summaries,
    std::span<const QuietAge> previous_quiet_ages,
    std::span<const Source> sources) {
  ActivationPlan plan;
  if (!detail::validate_input(config, fine_summaries, air_summaries,
                              previous_quiet_ages, sources, plan.error)) {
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
    detail::add_source_bins(source_bins, sources, config,
                            plan.candidate_source_tile_tests,
                            plan.source_bin_membership_count);
    plan.candidate_source_bin_count = source_bins.size();

    std::map<Key, bool> fine_support;
    std::map<Key, std::uint32_t> next_ages;
    for (const FineSummary& summary : fine_summaries) {
      if (!detail::allowed_key(summary.key, config)) continue;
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

    std::map<Key, bool> fine_needed;
    for (const auto& [key, ignored] : fine_support) {
      (void)ignored;
      double speed = 0.0;
      auto air = air_by_key.find(key);
      if (air != air_by_key.end()) speed = double(air->second->maximum[3]);
      const std::uint32_t radius = detail::transport_radius(
          speed, config.transport_dt, config.fine_spacing,
          config.fine_cells_per_tile, config.fine_min_apron);
      detail::add_cube(fine_needed, key, radius, config);
    }

    std::map<Key, bool> air_needed;
    for (const auto& [key, ignored] : fine_needed) {
      (void)ignored;
      detail::insert_key(air_needed, key, config);
    }

    // Material and source neighborhoods support coarse forcing. Halo-only
    // fine keys do not recursively create more material or air neighborhoods.
    for (const auto& [key, ignored] : fine_support) {
      (void)ignored;
      detail::add_cube(air_needed, key, config.air_material_apron, config);
    }

    for (const AirSummary& summary : air_summaries) {
      if (!detail::allowed_key(summary.key, config)) continue;
      const double speed = double(summary.maximum[3]);
      if (speed <= double(config.air_threshold)) continue;
      const std::uint32_t radius = detail::transport_radius(
          speed, config.transport_dt, config.air_spacing,
          config.air_cells_per_tile, config.air_apron);
      detail::add_cube(air_needed, summary.key, radius, config);
    }

    if (fine_needed.size() > config.max_generated_tiles ||
        air_needed.size() > config.max_generated_tiles) {
      throw Error::EnumerationLimitExceeded;
    }

    plan.needed_fine.reserve(fine_needed.size());
    for (const auto& [key, ignored] : fine_needed) {
      (void)ignored;
      plan.needed_fine.push_back(key);
    }
    // A quiet field value inside another seed's halo remains resident and is
    // not reported as dropped. A value outside the proposed list is retired.
    for (const FineSummary& summary : fine_summaries) {
      if (fine_needed.contains(summary.key)) continue;
      ++plan.dropped_optical.dropped_fine_tile_count;
      for (std::size_t channel = 0; channel < 4; ++channel) {
        plan.dropped_optical.dropped_channel_sum[channel] +=
            double(summary.sum[channel]);
      }
      const double cell_volume = double(config.fine_spacing) *
                                 double(config.fine_spacing) *
                                 double(config.fine_spacing);
      plan.dropped_optical.dropped_optical_mass +=
          double(summary.sum[0]) * cell_volume;
    }
    plan.needed_air.reserve(air_needed.size());
    for (const auto& [key, ignored] : air_needed) {
      (void)ignored;
      plan.needed_air.push_back(key);
    }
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

}  // namespace explosion_world_material
