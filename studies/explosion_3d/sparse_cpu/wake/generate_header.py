#!/usr/bin/env python3
"""Generate the wake-span planner from the current chunk-bitset planner.

Only the coarse velocity-wake expansion changes. The generated header exposes the CPU study API.
"""

from pathlib import Path
import argparse


HERE = Path(__file__).resolve().parent
SOURCE = HERE.parent / "reference/activation_sparse.h"
OUTPUT = Path(__file__).with_name("activation_spans.h")


CHUNK_METHOD = r'''    // Add a rectangular x/y footprint over one merged z span. The span is
    // the union of equal-radius velocity cubes for a fixed x/y center.
    void add_cube_z_span(std::int32_t center_x, std::int32_t center_y,
                         std::uint32_t radius, std::int64_t z_min,
                         std::int64_t z_max) {
        const std::int64_t r = radius;
        const std::int64_t min_x = std::int64_t(center_x) - r;
        const std::int64_t max_x = std::int64_t(center_x) + r;
        const std::int64_t min_y = std::max<std::int64_t>(0, std::int64_t(center_y) - r);
        const std::int64_t max_y = std::int64_t(center_y) + r;
        if (!representable_key(min_x, min_y, z_min) ||
            !representable_key(max_x, max_y, z_max)) {
            throw Error::KeyRangeOverflow;
        }

        std::int64_t clipped_min_x = min_x;
        std::int64_t clipped_max_x = max_x;
        std::int64_t clipped_min_y = min_y;
        std::int64_t clipped_max_y = max_y;
        std::int64_t clipped_min_z = z_min;
        std::int64_t clipped_max_z = z_max;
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

'''


WAKE_EXPANSION_SORT = r'''        // Group equal signed x/y/radius seeds, then merge touching or
        // overlapping z extents before adding their row masks. Preflight every
        // qualifying cube first. If any later radius/key failure could compete
        // with an earlier generated-capacity failure, replay the legacy bitset
        // planner in its original input order to preserve error precedence.
        struct WakeSeed {
            std::int32_t x;
            std::int32_t y;
            std::int32_t z;
            std::uint32_t radius;
        };
        std::vector<WakeSeed> wake_seeds;
        wake_seeds.reserve(air_summaries.size());
        bool reorder_safe = true;
        for (const AirSummary& summary : air_summaries) {
            if (!detail::allowed_key(summary.key, config))
                continue;
            const double speed = double(summary.maximum[3]);
            if (speed <= double(config.air_threshold))
                continue;

            std::uint32_t radius = 0;
            try {
                radius = detail::transport_radius(speed, config.transport_dt, config.air_spacing,
                                                  config.air_cells_per_tile, config.air_apron);
            } catch (Error) {
                reorder_safe = false;
                break;
            }
            const std::int64_t r = radius;
            const std::int64_t min_x = std::int64_t(summary.key.x) - r;
            const std::int64_t max_x = std::int64_t(summary.key.x) + r;
            const std::int64_t min_y =
                std::max<std::int64_t>(0, std::int64_t(summary.key.y) - r);
            const std::int64_t max_y = std::int64_t(summary.key.y) + r;
            const std::int64_t min_z = std::int64_t(summary.key.z) - r;
            const std::int64_t max_z = std::int64_t(summary.key.z) + r;
            if (!detail::representable_key(min_x, min_y, min_z) ||
                !detail::representable_key(max_x, max_y, max_z)) {
                reorder_safe = false;
                break;
            }
            wake_seeds.push_back(WakeSeed{summary.key.x, summary.key.y, summary.key.z, radius});
        }
        if (!reorder_safe) {
            return explosion_world_material_sparse::build_activation(
                config, fine_summaries, air_summaries, previous_quiet_ages, sources);
        }

        std::sort(wake_seeds.begin(), wake_seeds.end(), [](const WakeSeed& lhs, const WakeSeed& rhs) {
            if (lhs.x != rhs.x)
                return lhs.x < rhs.x;
            if (lhs.y != rhs.y)
                return lhs.y < rhs.y;
            if (lhs.radius != rhs.radius)
                return lhs.radius < rhs.radius;
            return lhs.z < rhs.z;
        });
        const auto same_group = [](const WakeSeed& lhs, const WakeSeed& rhs) noexcept {
            return lhs.x == rhs.x && lhs.y == rhs.y && lhs.radius == rhs.radius;
        };
        for (std::size_t first = 0; first < wake_seeds.size();) {
            const WakeSeed& group = wake_seeds[first];
            std::size_t end = first + 1;
            while (end < wake_seeds.size() && same_group(group, wake_seeds[end]))
                ++end;

            const std::int64_t radius = group.radius;
            std::int64_t span_min = std::int64_t(group.z) - radius;
            std::int64_t span_max = std::int64_t(group.z) + radius;
            for (std::size_t index = first + 1; index < end; ++index) {
                const std::int64_t next_min = std::int64_t(wake_seeds[index].z) - radius;
                const std::int64_t next_max = std::int64_t(wake_seeds[index].z) + radius;
                if (next_min <= span_max + 1) {
                    span_max = std::max(span_max, next_max);
                    continue;
                }
                air_needed.add_cube_z_span(group.x, group.y, group.radius, span_min, span_max);
                span_min = next_min;
                span_max = next_max;
            }
            air_needed.add_cube_z_span(group.x, group.y, group.radius, span_min, span_max);
            first = end;
        }
'''


WAKE_EXPANSION_MAP = r'''        // Group equal signed x/y/radius seeds, then merge touching or
        // overlapping z extents before adding their row masks. Preflight every
        // qualifying cube first. If any later radius/key failure could compete
        // with an earlier generated-capacity failure, replay the legacy bitset
        // planner in its original input order to preserve error precedence.
        struct GroupKey {
            std::int32_t x;
            std::int32_t y;
            std::uint32_t radius;
            auto operator<=>(const GroupKey&) const = default;
        };
        std::map<GroupKey, std::vector<std::int32_t>> wake_groups;
        bool reorder_safe = true;
        for (const AirSummary& summary : air_summaries) {
            if (!detail::allowed_key(summary.key, config))
                continue;
            const double speed = double(summary.maximum[3]);
            if (speed <= double(config.air_threshold))
                continue;

            std::uint32_t radius = 0;
            try {
                radius = detail::transport_radius(speed, config.transport_dt, config.air_spacing,
                                                  config.air_cells_per_tile, config.air_apron);
            } catch (Error) {
                reorder_safe = false;
                break;
            }
            const std::int64_t r = radius;
            const std::int64_t min_x = std::int64_t(summary.key.x) - r;
            const std::int64_t max_x = std::int64_t(summary.key.x) + r;
            const std::int64_t min_y =
                std::max<std::int64_t>(0, std::int64_t(summary.key.y) - r);
            const std::int64_t max_y = std::int64_t(summary.key.y) + r;
            const std::int64_t min_z = std::int64_t(summary.key.z) - r;
            const std::int64_t max_z = std::int64_t(summary.key.z) + r;
            if (!detail::representable_key(min_x, min_y, min_z) ||
                !detail::representable_key(max_x, max_y, max_z)) {
                reorder_safe = false;
                break;
            }
            wake_groups[{summary.key.x, summary.key.y, radius}].push_back(summary.key.z);
        }
        if (!reorder_safe) {
            return explosion_world_material_sparse::build_activation(
                config, fine_summaries, air_summaries, previous_quiet_ages, sources);
        }

        for (auto& [group, z_centers] : wake_groups) {
            std::sort(z_centers.begin(), z_centers.end());
            const std::int64_t radius = group.radius;
            std::int64_t span_min = std::int64_t(z_centers.front()) - radius;
            std::int64_t span_max = std::int64_t(z_centers.front()) + radius;
            for (std::size_t index = 1; index < z_centers.size(); ++index) {
                const std::int64_t next_min = std::int64_t(z_centers[index]) - radius;
                const std::int64_t next_max = std::int64_t(z_centers[index]) + radius;
                if (next_min <= span_max + 1) {
                    span_max = std::max(span_max, next_max);
                    continue;
                }
                air_needed.add_cube_z_span(group.x, group.y, group.radius, span_min, span_max);
                span_min = next_min;
                span_max = next_max;
            }
            air_needed.add_cube_z_span(group.x, group.y, group.radius, span_min, span_max);
        }
'''


WAKE_EXPANSION_STREAM = r'''        // Preflight in caller order before grouping. A radius/key hazard can
        // compete with an earlier capacity failure, so any such input follows
        // the legacy bitset planner unchanged.
        struct WakeSeed {
            std::int32_t x;
            std::int32_t y;
            std::int32_t z;
            std::uint32_t radius;
        };
        std::vector<WakeSeed> wake_seeds;
        wake_seeds.reserve(air_summaries.size());
        std::optional<Key> previous_air_key;
        bool input_sorted = true;
        bool reorder_safe = true;
        for (const AirSummary& summary : air_summaries) {
            if (previous_air_key && summary.key < *previous_air_key)
                input_sorted = false;
            previous_air_key = summary.key;
            if (!detail::allowed_key(summary.key, config))
                continue;
            const double speed = double(summary.maximum[3]);
            if (speed <= double(config.air_threshold))
                continue;

            std::uint32_t radius = 0;
            try {
                radius = detail::transport_radius(speed, config.transport_dt, config.air_spacing,
                                                  config.air_cells_per_tile, config.air_apron);
            } catch (Error) {
                reorder_safe = false;
                break;
            }
            const std::int64_t r = radius;
            const std::int64_t min_x = std::int64_t(summary.key.x) - r;
            const std::int64_t max_x = std::int64_t(summary.key.x) + r;
            const std::int64_t min_y =
                std::max<std::int64_t>(0, std::int64_t(summary.key.y) - r);
            const std::int64_t max_y = std::int64_t(summary.key.y) + r;
            const std::int64_t min_z = std::int64_t(summary.key.z) - r;
            const std::int64_t max_z = std::int64_t(summary.key.z) + r;
            if (!detail::representable_key(min_x, min_y, min_z) ||
                !detail::representable_key(max_x, max_y, max_z)) {
                reorder_safe = false;
                break;
            }
            wake_seeds.push_back(WakeSeed{summary.key.x, summary.key.y, summary.key.z, radius});
        }
        if (!reorder_safe) {
            return explosion_world_material_sparse::build_activation(
                config, fine_summaries, air_summaries, previous_quiet_ages, sources);
        }

        if (input_sorted) {
            struct PendingSpan {
                std::int64_t min;
                std::int64_t max;
            };
            std::map<std::uint32_t, PendingSpan> pending;
            std::int32_t column_x = 0;
            std::int32_t column_y = 0;
            bool have_column = false;
            const auto flush_column = [&]() {
                for (const auto& [radius, span] : pending) {
                    air_needed.add_cube_z_span(column_x, column_y, radius, span.min, span.max);
                }
            };
            for (const WakeSeed& seed : wake_seeds) {
                if (!have_column || seed.x != column_x || seed.y != column_y) {
                    if (have_column)
                        flush_column();
                    pending.clear();
                    column_x = seed.x;
                    column_y = seed.y;
                    have_column = true;
                }
                const std::int64_t radius = seed.radius;
                const std::int64_t next_min = std::int64_t(seed.z) - radius;
                const std::int64_t next_max = std::int64_t(seed.z) + radius;
                auto found = pending.find(seed.radius);
                if (found == pending.end()) {
                    pending.emplace(seed.radius, PendingSpan{next_min, next_max});
                } else if (next_min <= found->second.max + 1) {
                    found->second.max = std::max(found->second.max, next_max);
                } else {
                    air_needed.add_cube_z_span(column_x, column_y, seed.radius,
                                               found->second.min, found->second.max);
                    found->second = PendingSpan{next_min, next_max};
                }
            }
            if (have_column)
                flush_column();
        } else {
            struct GroupKey {
                std::int32_t x;
                std::int32_t y;
                std::uint32_t radius;
                auto operator<=>(const GroupKey&) const = default;
            };
            std::map<GroupKey, std::vector<std::int32_t>> wake_groups;
            for (const WakeSeed& seed : wake_seeds)
                wake_groups[{seed.x, seed.y, seed.radius}].push_back(seed.z);
            for (auto& [group, z_centers] : wake_groups) {
                std::sort(z_centers.begin(), z_centers.end());
                const std::int64_t radius = group.radius;
                std::int64_t span_min = std::int64_t(z_centers.front()) - radius;
                std::int64_t span_max = std::int64_t(z_centers.front()) + radius;
                for (std::size_t index = 1; index < z_centers.size(); ++index) {
                    const std::int64_t next_min = std::int64_t(z_centers[index]) - radius;
                    const std::int64_t next_max = std::int64_t(z_centers[index]) + radius;
                    if (next_min <= span_max + 1) {
                        span_max = std::max(span_max, next_max);
                        continue;
                    }
                    air_needed.add_cube_z_span(group.x, group.y, group.radius, span_min, span_max);
                    span_min = next_min;
                    span_max = next_max;
                }
                air_needed.add_cube_z_span(group.x, group.y, group.radius, span_min, span_max);
            }
        }
'''


def generate(strategy: str) -> None:
    text = SOURCE.read_text()
    text = text.replace(
        "#include \"activation.h\"\n",
        "#include \"../reference/activation.h\"\n"
        "#include \"../reference/activation_sparse.h\"\n",
        1,
    )
    text = text.replace(
        "namespace explosion_world_material_sparse {",
        "namespace explosion_world_material_spans {",
        1,
    )
    text = text.replace(
        "} // namespace explosion_world_material_sparse",
        "} // namespace explosion_world_material_spans",
        1,
    )
    chunk_anchor = "    [[nodiscard]] std::vector<Key> sorted_keys() const {\n"
    if text.count(chunk_anchor) != 1:
        raise RuntimeError("expected exactly one ChunkKeySet insertion anchor")
    text = text.replace(chunk_anchor, CHUNK_METHOD + chunk_anchor, 1)

    start = text.index("        // Material and source neighborhoods support coarse forcing.")
    old = r'''        for (const AirSummary& summary : air_summaries) {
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
'''
    offset = text.find(old, start)
    if offset < 0:
        raise RuntimeError("expected velocity-wake expansion block was not found")
    expansion = {
        "map": WAKE_EXPANSION_MAP,
        "sort": WAKE_EXPANSION_SORT,
        "stream": WAKE_EXPANSION_STREAM,
    }[strategy]
    text = text[:offset] + expansion + text[offset + len(old):]
    text = text.replace(
        "#pragma once\n",
        f"// Generated wake planner grouping strategy: {strategy}.\n#pragma once\n",
        1,
    )
    text += r'''
namespace explosion_world_material {

[[nodiscard]] inline ActivationPlan
build_activation_spans(const Config& config, std::span<const FineSummary> fine_summaries,
                       std::span<const AirSummary> air_summaries,
                       std::span<const QuietAge> previous_quiet_ages,
                       std::span<const Source> sources) {
    return explosion_world_material_spans::build_activation(
        config, fine_summaries, air_summaries, previous_quiet_ages, sources);
}

} // namespace explosion_world_material
'''
    OUTPUT.write_text(text)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--strategy", choices=("map", "sort", "stream"), default="map")
    generate(parser.parse_args().strategy)
