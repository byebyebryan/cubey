#include "pyro_3d_config.h"
#include "pyro_3d_project_config.h"
#include "pyro_3d_sources.h"

#include <cubey/core/frame_clock.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

namespace pyro = cubey::projects::fluid::pyro_3d;

void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void require_contains(const std::string& haystack, const char* needle, const char* message) {
    if (haystack.find(needle) == std::string::npos) {
        throw std::runtime_error(message);
    }
}

[[nodiscard]] std::size_t count_occurrences(const std::string& haystack, const char* needle) {
    std::size_t count = 0;
    std::size_t offset = 0;
    while ((offset = haystack.find(needle, offset)) != std::string::npos) {
        ++count;
        offset += std::string_view{needle}.size();
    }
    return count;
}

[[nodiscard]] std::string read_text_file(const std::filesystem::path& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("failed to open " + path.string());
    }
    std::ostringstream stream;
    stream << file.rdbuf();
    return stream.str();
}

[[nodiscard]] float length_squared(std::array<float, 3> value) {
    return (value[0] * value[0]) + (value[1] * value[1]) + (value[2] * value[2]);
}

[[nodiscard]] pyro::Pyro3DProjectConfig parse_project(std::vector<std::string> arguments,
                                                      pyro::Pyro3DMode mode) {
    std::vector<char*> argv;
    argv.reserve(arguments.size());
    for (std::string& argument : arguments) {
        argv.push_back(argument.data());
    }
    return pyro::parse_pyro_3d_project_config(static_cast<int>(argv.size()), argv.data(), mode);
}

void test_wide_explosion(const pyro::Pyro3DConfig& default_explosion_config) {
    const std::vector<std::string> wide_arguments{"explosion_3d",
                                                  "--pyro-domain-width",
                                                  "1.5",
                                                  "--pyro-tall-domain",
                                                  "--pyro-coarse-flow",
                                                  "--grid-width",
                                                  "384",
                                                  "--grid-height",
                                                  "512",
                                                  "--grid-depth",
                                                  "384",
                                                  "--shadow-grid-width",
                                                  "96",
                                                  "--shadow-grid-height",
                                                  "128",
                                                  "--shadow-grid-depth",
                                                  "96",
                                                  "--pyro-no-lateral-render-fade",
                                                  "--pyro-optical-step",
                                                  "0.0078125"};
    const auto wide = parse_project(wide_arguments, pyro::Pyro3DMode::Explosion).simulation;
    const double domain_width = wide.domain_width;
    require(wide.coarse_flow && wide.tall_domain && wide.domain_width == 1.5F &&
                domain_width / wide.grid_width == 1.0F / 256.0F &&
                domain_width / wide.grid_depth == 2.0 / wide.grid_height &&
                domain_width / wide.shadow_grid_width == 1.0F / 64.0F &&
                domain_width / wide.shadow_grid_depth == 2.0 / wide.shadow_grid_height,
            "wide mixed-resolution capture should preserve material, flow and shadow spacing");
    require(wide.no_lateral_render_fade && wide.optical_step == 1.0F / 128.0F,
            "optical diagnostics must survive CLI parsing");

    for (std::uint32_t tick = 17U; tick < 24U; ++tick) {
        const float width = static_cast<float>(tick) / 16.0F;
        const auto intermediate = parse_project(
                                      {"explosion_3d", "--pyro-domain-width",
                                       std::to_string(width)},
                                      pyro::Pyro3DMode::Explosion)
                                      .simulation;
        require(intermediate.domain_width == width &&
                    pyro::is_supported_explosion_domain_width(intermediate.domain_width),
                "every intermediate 1/16 Explosion domain width should be accepted");
    }

    const auto intermediate = parse_project(
                                  {"explosion_3d", "--pyro-domain-width", "1.25",
                                   "--pyro-tall-domain", "--pyro-coarse-flow", "--grid-width",
                                   "160", "--grid-height", "256", "--grid-depth", "160",
                                   "--shadow-grid-width", "40", "--shadow-grid-height", "64",
                                   "--shadow-grid-depth", "40"},
                                  pyro::Pyro3DMode::Explosion)
                                  .simulation;
    const double intermediate_domain = intermediate.domain_width;
    require(intermediate.domain_width == 1.25F && intermediate.grid_width == 160U &&
                intermediate.grid_depth == 160U && intermediate.grid_height == 256U &&
                intermediate_domain / intermediate.grid_width == 1.0 / 128.0 &&
                intermediate_domain / intermediate.grid_depth == 1.0 / 128.0 &&
                2.0 / intermediate.grid_height == 1.0 / 128.0 &&
                intermediate_domain / (intermediate.grid_width / 2U) ==
                    2.0 / (intermediate.grid_height / 2U) &&
                intermediate_domain / intermediate.shadow_grid_width == 1.0 / 32.0 &&
                2.0 / intermediate.shadow_grid_height == 1.0 / 32.0 &&
                intermediate_domain / intermediate.shadow_grid_depth == 1.0 / 32.0,
            "1.25-wide domain should keep material, half-flow and shadow cells isotropic");

    const std::vector<std::string> wider_arguments{"explosion_3d",
                                                   "--pyro-domain-width",
                                                   "2.125",
                                                   "--pyro-tall-domain",
                                                   "--pyro-coarse-flow",
                                                   "--grid-width",
                                                   "272",
                                                   "--grid-height",
                                                   "256",
                                                   "--grid-depth",
                                                   "272"};
    const auto wider = parse_project(wider_arguments, pyro::Pyro3DMode::Explosion).simulation;
    const double wider_domain = wider.domain_width;
    const double lateral_pitch = wider_domain / wider.grid_width;
    const double vertical_pitch = 2.0 / wider.grid_height;
    const double half_flow_lateral_pitch = wider_domain / (wider.grid_width / 2U);
    const double half_flow_vertical_pitch = 2.0 / (wider.grid_height / 2U);
    require(wider.coarse_flow && wider.tall_domain && wider.domain_width == 2.125F &&
                wider.grid_width == 272U && wider.grid_height == 256U && wider.grid_depth == 272U &&
                lateral_pitch == 1.0 / 128.0 &&
                wider_domain / wider.grid_depth == vertical_pitch &&
                half_flow_lateral_pitch == half_flow_vertical_pitch,
            "2.125-wide tall domain should keep smoke and half-flow cell pitches isotropic");

    auto reference_sources = pyro::create_pyro_3d_sources(default_explosion_config);
    auto wide_sources = pyro::create_pyro_3d_sources(wide);
    auto wider_sources = pyro::create_pyro_3d_sources(wider);
    const cubey::FrameTiming source_time{
        .delta_seconds = 1.0 / 60.0, .elapsed_seconds = 0.2, .frame_index = 12};
    const auto reference_gpu =
        pyro::update_pyro_3d_sources(reference_sources, default_explosion_config, source_time);
    const auto wide_gpu = pyro::update_pyro_3d_sources(wide_sources, wide, source_time);
    const auto wider_gpu = pyro::update_pyro_3d_sources(wider_sources, wider, source_time);
    require(reference_gpu.size() == wide_gpu.size() && reference_gpu.size() == wider_gpu.size(),
            "domain width studies should preserve emitter count");
    for (std::size_t i = 0; i < reference_gpu.size(); ++i) {
        require(reference_gpu[i].position_radius == wide_gpu[i].position_radius &&
                    reference_gpu[i].velocity_strength == wide_gpu[i].velocity_strength &&
                    reference_gpu[i].material_amount == wide_gpu[i].material_amount,
                "domain width should preserve world-space source placement, strength and timing");
        require(reference_gpu[i].position_radius == wider_gpu[i].position_radius &&
                    reference_gpu[i].velocity_strength == wider_gpu[i].velocity_strength &&
                    reference_gpu[i].material_amount == wider_gpu[i].material_amount,
                "2.125 domain width should preserve source origin, strength and timing");
    }
    for (const auto& arguments : std::array<std::vector<std::string>, 4>{
             std::vector<std::string>{"explosion_3d", "--pyro-domain-width", "1.03125"},
             std::vector<std::string>{"explosion_3d", "--pyro-domain-width", "1.5625"},
             std::vector<std::string>{"explosion_3d", "--pyro-domain-width", "2.0"},
             std::vector<std::string>{"explosion_3d", "--pyro-optical-step", "0.00001"}}) {
        bool rejected = false;
        try {
            static_cast<void>(parse_project(arguments, pyro::Pyro3DMode::Explosion));
        } catch (const std::runtime_error&) {
            rejected = true;
        }
        require(rejected, "unsupported domain and optical controls should fail at startup");
    }
}

void test_airflow_widths(const pyro::Pyro3DConfig& default_fire_config) {
    struct WidthCase {
        const char* argument;
        float width;
        std::uint32_t flow_xz;
    };
    constexpr std::array<WidthCase, 5> cases{{
        {"1", 1.0F, 64U},
        {"1.25", 1.25F, 80U},
        {"1.5", 1.5F, 96U},
        {"1.75", 1.75F, 112U},
        {"2", 2.0F, 128U},
    }};

    require(!default_fire_config.airflow_width.has_value(),
            "Fire should leave the optional airflow study disabled by default");
    const auto default_flow = pyro::pyro_3d_flow_extent(default_fire_config);
    require(default_flow.width == default_fire_config.grid_width &&
                default_flow.height == default_fire_config.grid_height &&
                default_flow.depth == default_fire_config.grid_depth,
            "the omitted airflow option should preserve the full-resolution flow extent");

    for (const WidthCase& width_case : cases) {
        const auto config = parse_project({"fire_3d", "--headless", "--pyro-coarse-flow",
                                           "--pyro-airflow-width", width_case.argument},
                                          pyro::Pyro3DMode::Fire)
                                 .simulation;
        const auto extent = pyro::pyro_3d_flow_extent(config);
        const std::uint32_t base_flow_x = config.grid_width / 2U;
        const std::uint32_t base_flow_z = config.grid_depth / 2U;
        require(config.airflow_width == width_case.width && config.headless && config.coarse_flow &&
                    config.domain_width == 1.0F,
                "the Fire airflow option should preserve opt-in, headless, coarse, unit material settings");
        require(config.grid_width == 128U && config.grid_depth == 128U &&
                    extent.width == width_case.flow_xz && extent.depth == width_case.flow_xz &&
                    extent.height == config.grid_height / 2U,
                "airflow width should scale only X/Z from the prior half-resolution extent");
        require((extent.width - base_flow_x) % 2U == 0U &&
                    (extent.depth - base_flow_z) % 2U == 0U,
                "centered airflow margins should align to integral coarse cells");
        require(config.shadow_grid_width == default_fire_config.shadow_grid_width &&
                    config.shadow_grid_height == default_fire_config.shadow_grid_height &&
                    config.shadow_grid_depth == default_fire_config.shadow_grid_depth,
                "airflow width should not change the independent shadow grid");
    }

    const auto wide_256 = parse_project({"fire_3d", "--headless", "--pyro-coarse-flow",
                                         "--pyro-airflow-width", "2", "--grid-width", "256",
                                         "--grid-depth", "256"},
                                        pyro::Pyro3DMode::Fire)
                            .simulation;
    const auto wide_256_extent = pyro::pyro_3d_flow_extent(wide_256);
    require(wide_256_extent.width == 256U && wide_256_extent.depth == 256U &&
                wide_256_extent.height == wide_256.grid_height / 2U &&
                wide_256.grid_width == 256U && wide_256.grid_depth == 256U,
            "a 256-wide material grid should support the doubled centered airflow extent");

    const auto rejects = [](std::vector<std::string> arguments, const char* message) {
        bool rejected = false;
        try {
            static_cast<void>(parse_project(std::move(arguments), pyro::Pyro3DMode::Fire));
        } catch (const std::runtime_error&) {
            rejected = true;
        }
        require(rejected, message);
    };
    rejects({"fire_3d", "--pyro-coarse-flow", "--pyro-airflow-width", "1.25"},
            "airflow width should require headless mode");
    rejects({"fire_3d", "--headless", "--pyro-airflow-width", "1.25"},
            "airflow width should require coarse flow");
    rejects({"fire_3d", "--headless", "--pyro-coarse-flow", "--grid-width", "100",
             "--pyro-airflow-width", "1.25"},
            "airflow width should reject fractional coarse X dimensions");
    rejects({"fire_3d", "--headless", "--pyro-coarse-flow", "--grid-width", "40",
             "--pyro-airflow-width", "1.25"},
            "airflow width should reject half-cell centered margins");
    rejects({"fire_3d", "--headless", "--pyro-coarse-flow", "--pyro-airflow-width", "1.125"},
            "airflow width should reject values outside its quarter-step set");
    bool explosion_rejected = false;
    try {
        static_cast<void>(parse_project({"explosion_3d", "--pyro-airflow-width", "1.5"},
                                        pyro::Pyro3DMode::Explosion));
    } catch (const std::runtime_error&) {
        explosion_rejected = true;
    }
    require(explosion_rejected, "airflow width CLI option should remain Fire-only");
}

} // namespace

int main() {
    namespace pyro = cubey::projects::fluid::pyro_3d;

    try {
        const pyro::Pyro3DConfig config;
        constexpr std::size_t kExpectedCellCount =
            std::size_t{128} * std::size_t{128} * std::size_t{128};
        require(config.grid_width == 128, "pyro 3D should default to 128 columns");
        require(config.grid_height == 128, "pyro 3D should default to 128 rows");
        require(config.grid_depth == 128, "pyro 3D should default to 128 slices");
        require(config.mode == pyro::Pyro3DMode::Fire,
                "pyro 3D standalone config should default to fire mode");
        require(config.source_count == 1, "pyro 3D fire should default to one source");
        require(config.source_radius == pyro::kDefaultFireSourceRadius,
                "pyro 3D fire should default to the wider burner radius");
        require(config.source_center_height == pyro::kDefaultFire3DSourceHeight,
                "pyro 3D fire should default to the lower burner height");
        require(config.pressure_iterations == 12,
                "pyro 3D pressure solve should default to a small 3D budget");
        require(config.raymarch_steps == 128, "pyro 3D should default to one step per slice");
        require(config.shadow_grid_width == 64, "pyro 3D should default to a 64-wide shadow grid");
        require(config.shadow_grid_height == 64, "pyro 3D should default to a 64-high shadow grid");
        require(config.shadow_grid_depth == 64, "pyro 3D should default to a 64-deep shadow grid");
        require(config.shadow_steps == 64, "pyro 3D shadow rays should default to 64 steps");
        require(config.shadow_update_interval == 1,
                "pyro 3D should update shadows every frame by default");
        require(config.density_decay_per_second == 0.99F,
                "pyro 3D density decay should match the tuned default");
        require(config.velocity_decay_per_second == 0.99F,
                "pyro 3D velocity decay should match the tuned default");
        require(config.source_velocity_strength == 8.5F,
                "pyro 3D source force should match the tuned default");
        require(config.source_smoke_amount == 16.0F,
                "pyro 3D source soot should match the tuned default");
        require(config.source_heat_amount == 2.8F,
                "pyro 3D source temperature should match the tuned default");
        require(config.source_flame_amount == 4.0F,
                "pyro 3D source fuel should match the tuned default");
        require(config.explosion_interval_seconds == 3.0F,
                "pyro 3D explosion interval should match the tuned default");
        require(config.explosion_duration_seconds == 0.50F,
                "pyro 3D explosion duration should match the tuned default");
        require(config.explosion_boost == 20.0F,
                "pyro 3D explosion boost should match the tuned default");
        require(config.fire_ignition_temperature == 0.22F,
                "pyro 3D ignition should match the tuned default");
        require(config.fire_burn_rate == 4.0F, "pyro 3D burn rate should match the tuned default");
        require(config.fire_heat_output == 2.8F,
                "pyro 3D heat output should match the tuned default");
        require(config.fire_soot_yield == 0.45F,
                "pyro 3D soot yield should match the tuned default");
        require(config.fire_expansion == 1.35F,
                "pyro 3D fire expansion should match the tuned default");
        require(config.fire_flame_cooling == 3.8F,
                "pyro 3D fire flame cooling should match the tuned default");
        require(config.fire_shredding == 3.6F,
                "pyro 3D fire shredding should match the tuned default");
        require(config.fire_turbulence == 0.95F,
                "pyro 3D fire turbulence should match the tuned default");
        require(config.obstacle_center_height == pyro::kDefaultPyro3DObstacleHeight,
                "pyro 3D obstacle height should match the tuned default");
        require(config.obstacle_radius == pyro::kDefaultPyro3DObstacleRadius,
                "pyro 3D obstacle radius should match the tuned default");
        require(config.vorticity_strength == 1.0F,
                "pyro 3D vorticity should match the tuned default");
        require(config.buoyancy_strength == 2.5F,
                "pyro 3D buoyancy should default to a presentation plume force");
        require(config.absorption == 28.0F, "pyro 3D absorption should match the tuned default");
        require(config.emission == 2.0F, "pyro 3D light emission should match the tuned default");
        require(config.shadow_absorption == 50.0F,
                "pyro 3D shadow absorption should match the tuned default");
        require(config.ambient_light == 0.5F,
                "pyro 3D ambient light should match the tuned default");
        require(pyro::kPyro3DRenderPushConstantFloatCount == 32,
                "pyro 3D render push constants should include style controls");
        require(config.render_exposure == 0.42F,
                "pyro 3D fire render exposure should match the tuned default");
        require(config.render_background_lift == 0.42F,
                "pyro 3D backdrop lift should match the tuned default");
        require(config.render_rim_strength == 1.25F,
                "pyro 3D rim strength should match the tuned default");
        require(config.render_scatter_strength == 1.15F,
                "pyro 3D scatter strength should match the tuned default");
        require(config.render_smoke_warmth == 0.18F,
                "pyro 3D smoke warmth should match the tuned default");
        require(config.render_flame_intensity == 1.65F,
                "pyro 3D flame intensity should match the tuned default");
        require(config.render_flame_core_strength == 1.35F,
                "pyro 3D flame core should match the tuned default");
        require(pyro::volume_cell_count(config) == kExpectedCellCount,
                "pyro 3D cell count should multiply all dimensions");
        require(pyro::volume_byte_size(config, 8) == 8U * kExpectedCellCount,
                "pyro 3D generic byte size should use caller-provided cell bytes");
        require(pyro::shadow_volume_cell_count(config) ==
                    std::size_t{64} * std::size_t{64} * std::size_t{64},
                "pyro 3D shadow cell count should use the decoupled shadow grid");
        require(pyro::next_debug_view(pyro::Pyro3DDebugView::Smoke) ==
                    pyro::Pyro3DDebugView::DensitySlice,
                "pyro 3D debug view should cycle from smoke to density slice");
        require(pyro::next_debug_view(pyro::Pyro3DDebugView::DensitySlice) ==
                    pyro::Pyro3DDebugView::Velocity,
                "pyro 3D debug view should cycle from density slice to velocity");
        require(pyro::next_debug_view(pyro::Pyro3DDebugView::Velocity) ==
                    pyro::Pyro3DDebugView::Smoke,
                "pyro 3D debug view should cycle from velocity to smoke");

        const pyro::Pyro3DProjectConfig default_project_config;
        const pyro::Pyro3DConfig default_fire_config = pyro::pyro_3d_config_from_options(
            default_project_config.grid, default_project_config.pyro, pyro::Pyro3DMode::Fire,
            default_project_config.common);
        test_airflow_widths(default_fire_config);
        require(default_fire_config.explosion_smoke_expansion_per_second == 0.0F,
                "fire should keep hot-smoke expansion disabled by default");
        require(default_fire_config.source_count == config.source_count,
                "default run config should preserve fire source count");
        require(default_fire_config.fire_burner == pyro::FireBurner::Rolling &&
                    default_fire_config.source_radius == 0.11F &&
                    default_fire_config.obstacle_radius == 0.0F,
                "Fire should launch the single unobstructed rolling burner");
        require(default_fire_config.source_center_height == config.source_center_height,
                "default run config should preserve fire source height");
        require(default_fire_config.fire_burn_rate == config.fire_burn_rate,
                "default run config should preserve fire burn rate");
        require(default_fire_config.fire_heat_output == config.fire_heat_output,
                "default run config should preserve fire heat output");
        require(default_fire_config.fire_expansion == 1.10F,
                "default run config should preserve fire expansion");
        require(default_fire_config.fire_turbulence == 1.2F,
                "default run config should preserve fire turbulence");
        require(default_fire_config.render_exposure == config.render_exposure,
                "default run config should preserve fire render exposure");
        require(default_fire_config.render_smoke_warmth == config.render_smoke_warmth,
                "default run config should preserve fire smoke warmth");
        const pyro::Pyro3DConfig default_explosion_config = pyro::pyro_3d_config_from_options(
            default_project_config.grid, default_project_config.pyro, pyro::Pyro3DMode::Explosion,
            default_project_config.common);
        require(default_explosion_config.domain_width == 1.0F &&
                    !default_explosion_config.no_lateral_render_fade &&
                    default_explosion_config.optical_step == 0.0F,
                "default explosion should keep the authored domain and optical sampling");
        require(default_explosion_config.explosion_smoke_expansion_per_second == 0.0F,
                "explosion hot-smoke expansion should be disabled by default");
        for (const float invalid :
             std::array<float, 3>{-0.1F, std::numeric_limits<float>::quiet_NaN(),
                                  std::numeric_limits<float>::infinity()}) {
            bool rejected = false;
            try {
                pyro::Pyro3DProjectConfig invalid_smoke_expansion;
                invalid_smoke_expansion.pyro.explosion_smoke_expansion_per_second = invalid;
                static_cast<void>(pyro::pyro_3d_config_from_options(
                    invalid_smoke_expansion.grid, invalid_smoke_expansion.pyro,
                    pyro::Pyro3DMode::Explosion, invalid_smoke_expansion.common));
            } catch (const std::runtime_error&) {
                rejected = true;
            }
            require(rejected,
                    "config resolver should reject negative and nonfinite hot-smoke expansion");
        }
        test_wide_explosion(default_explosion_config);
        require(default_explosion_config.source_count == pyro::kDefaultExplosion3DSourceCount,
                "pyro 3D explosion should default to a shell source layout");
        require(default_explosion_config.source_radius == pyro::kDefaultExplosion3DSourceRadius,
                "pyro 3D explosion should default to a compact impulse radius");
        require(default_explosion_config.source_center_height ==
                    pyro::kDefaultExplosion3DSourceHeight,
                "pyro 3D explosion should default to a lower source height");
        require(default_explosion_config.density_decay_per_second == 0.97F,
                "pyro 3D explosion should use the tuned density decay");
        require(default_explosion_config.explosion_duration_seconds == 0.50F,
                "pyro 3D explosion should use the tuned impulse duration");
        require(default_explosion_config.explosion_boost == 20.0F,
                "pyro 3D explosion should use the tuned impulse boost");
        require(default_explosion_config.source_velocity_strength == 8.5F,
                "pyro 3D explosion should keep its impulse force baseline");
        require(default_explosion_config.source_smoke_amount == 8.0F,
                "pyro 3D explosion should keep its smoke baseline");
        require(default_explosion_config.source_heat_amount == 2.6F,
                "pyro 3D explosion should keep its heat baseline");
        require(default_explosion_config.source_flame_amount == 4.5F,
                "pyro 3D explosion should keep its flame baseline");
        require(default_explosion_config.fire_expansion == 1.0F,
                "pyro 3D explosion should keep its expansion baseline");
        require(default_explosion_config.fire_flame_cooling == 3.4F,
                "pyro 3D explosion should keep its cooling baseline");
        require(default_explosion_config.obstacle_center_height ==
                    pyro::kDefaultExplosion3DObstacleHeight,
                "pyro 3D explosion should keep the higher-volume obstacle baseline");
        require(default_explosion_config.obstacle_radius == 0.0F,
                "pyro 3D explosion should disable the obstacle by default");
        require(default_explosion_config.buoyancy_strength == 1.35F,
                "pyro 3D explosion should keep its buoyancy baseline");
        require(default_explosion_config.absorption == 15.0F,
                "pyro 3D explosion should keep its smoke opacity baseline");
        require(default_explosion_config.render_exposure == 0.64F,
                "pyro 3D explosion should default to higher render exposure");
        require(default_explosion_config.render_rim_strength == 1.55F,
                "pyro 3D explosion should default to stronger rim lighting");
        require(default_explosion_config.render_scatter_strength == 1.38F,
                "pyro 3D explosion should default to stronger forward scatter");
        require(default_explosion_config.render_smoke_warmth == 0.24F,
                "pyro 3D explosion should default to cooler smoke");
        require(default_explosion_config.render_flame_intensity == 2.35F,
                "pyro 3D explosion should default to brighter flame");
        require(default_explosion_config.render_flame_core_strength == 2.10F,
                "pyro 3D explosion should default to a brighter flame core");
        pyro::Pyro3DProjectConfig explicit_default_radius_config;
        explicit_default_radius_config.pyro.source_radius = pyro::kDefaultPyro3DSourceRadius;
        const pyro::Pyro3DConfig explicit_fire_radius_config = pyro::pyro_3d_config_from_options(
            explicit_default_radius_config.grid, explicit_default_radius_config.pyro,
            pyro::Pyro3DMode::Fire, explicit_default_radius_config.common);
        const pyro::Pyro3DConfig explicit_explosion_radius_config =
            pyro::pyro_3d_config_from_options(
                explicit_default_radius_config.grid, explicit_default_radius_config.pyro,
                pyro::Pyro3DMode::Explosion, explicit_default_radius_config.common);
        require(explicit_fire_radius_config.source_radius == pyro::kDefaultPyro3DSourceRadius,
                "explicit default-size source radius should override fire mode radius");
        require(explicit_explosion_radius_config.source_radius == pyro::kDefaultPyro3DSourceRadius,
                "explicit default-size source radius should override explosion mode radius");

        pyro::Pyro3DProjectConfig explicit_source_height_config;
        explicit_source_height_config.pyro.source_height = 0.21F;
        const pyro::Pyro3DConfig explicit_fire_height_config = pyro::pyro_3d_config_from_options(
            explicit_source_height_config.grid, explicit_source_height_config.pyro,
            pyro::Pyro3DMode::Fire, explicit_source_height_config.common);
        const pyro::Pyro3DConfig explicit_explosion_height_config =
            pyro::pyro_3d_config_from_options(
                explicit_source_height_config.grid, explicit_source_height_config.pyro,
                pyro::Pyro3DMode::Explosion, explicit_source_height_config.common);
        require(explicit_fire_height_config.source_center_height == 0.21F,
                "explicit source height should override fire mode height");
        require(explicit_explosion_height_config.source_center_height == 0.21F,
                "explicit source height should override explosion mode height");

        pyro::Pyro3DProjectConfig run_config;
        run_config.grid.width = 64;
        run_config.grid.height = 48;
        run_config.grid.depth = 32;
        run_config.pyro.shadow_grid_width = 24;
        run_config.pyro.shadow_grid_height = 20;
        run_config.pyro.shadow_grid_depth = 16;
        run_config.pyro.shadow_steps = 48;
        run_config.pyro.shadow_update_interval = 3;
        run_config.pyro.sources = 6;
        run_config.pyro.source_radius = 0.08F;
        run_config.pyro.source_force = 7.5F;
        run_config.pyro.soot = 6.5F;
        run_config.pyro.temperature = 1.75F;
        run_config.pyro.fuel = 2.5F;
        run_config.pyro.ignition_temperature = 0.31F;
        run_config.pyro.burn_rate = 4.5F;
        run_config.pyro.heat_output = 3.25F;
        run_config.pyro.soot_yield = 0.22F;
        run_config.pyro.expansion = 1.8F;
        run_config.pyro.flame_cooling = 2.75F;
        run_config.pyro.shredding = 3.5F;
        run_config.pyro.turbulence = 0.85F;
        run_config.pyro.obstacle_height = 0.58F;
        run_config.pyro.obstacle_radius = 0.18F;
        run_config.pyro.buoyancy = 1.75F;
        run_config.pyro.explosion_interval_seconds = 2.5F;
        run_config.pyro.explosion_duration_seconds = 0.18F;
        run_config.pyro.explosion_boost = 22.0F;

        const pyro::Pyro3DConfig fire_config = pyro::pyro_3d_config_from_options(
            run_config.grid, run_config.pyro, pyro::Pyro3DMode::Fire, run_config.common);
        require(fire_config.mode == pyro::Pyro3DMode::Fire,
                "pyro 3D config should honor requested fire mode");
        require(fire_config.grid_width == 64, "pyro 3D config should honor run config width");
        require(fire_config.grid_height == 48, "pyro 3D config should honor run config height");
        require(fire_config.grid_depth == 32, "pyro 3D config should honor run config depth");
        require(fire_config.shadow_grid_width == 24,
                "pyro 3D config should honor run config shadow width");
        require(fire_config.shadow_grid_height == 20,
                "pyro 3D config should honor run config shadow height");
        require(fire_config.shadow_grid_depth == 16,
                "pyro 3D config should honor run config shadow depth");
        require(fire_config.shadow_steps == 48,
                "pyro 3D config should honor run config shadow steps");
        require(fire_config.shadow_update_interval == 3,
                "pyro 3D config should honor run config shadow update interval");
        require(fire_config.source_count == 6,
                "pyro 3D config should honor run config source count");
        require(fire_config.source_radius == 0.08F,
                "pyro 3D config should honor run config source radius");
        require(fire_config.source_velocity_strength == 7.5F,
                "pyro 3D config should honor run config source force");
        require(fire_config.source_smoke_amount == 6.5F,
                "pyro 3D config should honor run config soot amount");
        require(fire_config.source_heat_amount == 1.75F,
                "pyro 3D config should honor run config temperature amount");
        require(fire_config.source_flame_amount == 2.5F,
                "pyro 3D config should honor run config fuel amount");
        require(fire_config.explosion_interval_seconds == 2.5F,
                "pyro 3D config should honor run config explosion interval");
        require(fire_config.explosion_duration_seconds == 0.18F,
                "pyro 3D config should honor run config explosion duration");
        require(fire_config.explosion_boost == 22.0F,
                "pyro 3D config should honor run config explosion boost");
        require(fire_config.fire_ignition_temperature == 0.31F,
                "pyro 3D config should honor run config ignition");
        require(fire_config.fire_burn_rate == 4.5F,
                "pyro 3D config should honor run config burn rate");
        require(fire_config.fire_heat_output == 3.25F,
                "pyro 3D config should honor run config heat output");
        require(fire_config.fire_soot_yield == 0.22F,
                "pyro 3D config should honor run config soot yield");
        require(fire_config.fire_expansion == 1.8F,
                "pyro 3D config should honor run config expansion");
        require(fire_config.fire_flame_cooling == 2.75F,
                "pyro 3D config should honor run config flame cooling");
        require(fire_config.fire_shredding == 3.5F,
                "pyro 3D config should honor run config shredding");
        require(fire_config.fire_turbulence == 0.85F,
                "pyro 3D config should honor run config turbulence");
        require(fire_config.obstacle_center_height == 0.58F,
                "pyro 3D config should honor run config obstacle height");
        require(fire_config.obstacle_radius == 0.18F,
                "pyro 3D config should honor run config obstacle radius");
        require(fire_config.buoyancy_strength == 1.75F,
                "pyro 3D config should honor run config buoyancy");

        bool threw_for_too_many_sources = false;
        try {
            pyro::Pyro3DProjectConfig invalid_source_config;
            invalid_source_config.pyro.sources = pyro::kMaxPyro3DSourceCount + 1U;
            static_cast<void>(pyro::pyro_3d_config_from_options(
                invalid_source_config.grid, invalid_source_config.pyro, pyro::Pyro3DMode::Fire,
                invalid_source_config.common));
        } catch (const std::runtime_error&) {
            threw_for_too_many_sources = true;
        }
        require(threw_for_too_many_sources,
                "pyro 3D config should reject source counts above the shader policy limit");
        bool threw_for_invalid_source_height = false;
        try {
            pyro::Pyro3DProjectConfig invalid_source_config;
            invalid_source_config.pyro.source_height = 1.2F;
            static_cast<void>(pyro::pyro_3d_config_from_options(
                invalid_source_config.grid, invalid_source_config.pyro, pyro::Pyro3DMode::Fire,
                invalid_source_config.common));
        } catch (const std::runtime_error&) {
            threw_for_invalid_source_height = true;
        }
        require(threw_for_invalid_source_height,
                "pyro 3D config should reject source heights outside the volume");
        bool threw_for_invalid_obstacle_height = false;
        try {
            pyro::Pyro3DProjectConfig invalid_obstacle_config;
            invalid_obstacle_config.pyro.obstacle_height = 1.2F;
            static_cast<void>(pyro::pyro_3d_config_from_options(
                invalid_obstacle_config.grid, invalid_obstacle_config.pyro, pyro::Pyro3DMode::Fire,
                invalid_obstacle_config.common));
        } catch (const std::runtime_error&) {
            threw_for_invalid_obstacle_height = true;
        }
        require(threw_for_invalid_obstacle_height,
                "pyro 3D config should reject obstacle heights outside the volume");
        bool threw_for_invalid_obstacle_radius = false;
        try {
            pyro::Pyro3DProjectConfig invalid_obstacle_config;
            invalid_obstacle_config.pyro.obstacle_radius = 0.6F;
            static_cast<void>(pyro::pyro_3d_config_from_options(
                invalid_obstacle_config.grid, invalid_obstacle_config.pyro, pyro::Pyro3DMode::Fire,
                invalid_obstacle_config.common));
        } catch (const std::runtime_error&) {
            threw_for_invalid_obstacle_radius = true;
        }
        require(threw_for_invalid_obstacle_radius,
                "pyro 3D config should reject obstacle radii outside the volume");

        std::vector<pyro::Pyro3DSourceState> fire_sources =
            pyro::create_pyro_3d_sources(fire_config);
        require(fire_sources.size() == 6, "pyro 3D source state should match configured count");
        require(fire_sources.front().position[1] < 0.12F,
                "pyro 3D fire should originate near the lower burner");
        require(length_squared(fire_sources.front().velocity) > 0.0F,
                "pyro 3D source should carry a velocity direction");
        require(fire_sources.front().material_amount[0] < fire_config.source_smoke_amount,
                "pyro 3D fire should use less soot than configured source soot");
        require(fire_sources.front().material_amount[1] > fire_config.source_heat_amount,
                "pyro 3D fire should boost source temperature");
        require(fire_sources.front().material_amount[2] == 0.0F,
                "pyro 3D fire source should let combustion create visible flame");
        require(fire_sources.front().material_amount[3] > fire_config.source_flame_amount,
                "pyro 3D fire should treat the source fuel amount as fuel");
        const std::vector<pyro::Pyro3DSourceGpu> fire_gpu =
            pyro::pyro_3d_sources_to_gpu(fire_sources, fire_config);
        require(fire_gpu.size() == 6, "pyro 3D GPU source state should match state count");
        require(fire_gpu.front().position_radius[3] == fire_config.source_radius,
                "pyro 3D GPU source should carry configured radius");
        require(fire_gpu.front().velocity_strength[3] == fire_config.source_velocity_strength,
                "pyro 3D GPU source should carry configured force");
        require(pyro::pyro_3d_source_byte_size(fire_config) == sizeof(pyro::Pyro3DSourceGpu) * 6U,
                "pyro 3D active source byte size should match configured count");
        require(pyro::pyro_3d_source_capacity_byte_size() ==
                    sizeof(pyro::Pyro3DSourceGpu) * pyro::kMaxPyro3DSourceCount,
                "pyro 3D source capacity byte size should cover the shader policy limit");

        const std::vector<pyro::Pyro3DSourceGpu> early_fire_gpu =
            pyro::update_pyro_3d_sources(fire_sources, fire_config,
                                         {
                                             .delta_seconds = fire_config.fixed_delta_seconds,
                                             .elapsed_seconds = 0.25,
                                             .frame_index = 1,
                                         });
        const std::vector<pyro::Pyro3DSourceGpu> later_fire_gpu =
            pyro::update_pyro_3d_sources(fire_sources, fire_config,
                                         {
                                             .delta_seconds = fire_config.fixed_delta_seconds,
                                             .elapsed_seconds = 0.75,
                                             .frame_index = 2,
                                         });
        require(early_fire_gpu.front().position_radius != later_fire_gpu.front().position_radius,
                "pyro 3D fire source turbulence should jitter source position/radius over time");
        require(early_fire_gpu.front().material_amount[3] !=
                    later_fire_gpu.front().material_amount[3],
                "pyro 3D fire source turbulence should vary fuel over time");

        const pyro::Pyro3DConfig explosion_config = pyro::pyro_3d_config_from_options(
            run_config.grid, run_config.pyro, pyro::Pyro3DMode::Explosion, run_config.common);
        require(explosion_config.mode == pyro::Pyro3DMode::Explosion,
                "pyro 3D config should honor requested explosion mode");
        std::vector<pyro::Pyro3DSourceState> explosion_sources =
            pyro::create_pyro_3d_sources(explosion_config);
        require(explosion_sources.front().position[1] > 0.09F &&
                    explosion_sources.front().position[1] < 0.13F,
                "pyro 3D explosion should originate near the lower source height");
        require(explosion_sources.front().material_amount[2] > explosion_config.source_flame_amount,
                "pyro 3D explosion should start with a hot flame core");
        const std::vector<pyro::Pyro3DSourceGpu> explosion_active_gpu =
            pyro::update_pyro_3d_sources(explosion_sources, explosion_config,
                                         {
                                             .delta_seconds = explosion_config.fixed_delta_seconds,
                                             .elapsed_seconds = 2.5,
                                             .frame_index = 1,
                                         });
        require(explosion_active_gpu.front().material_amount[0] >
                    explosion_config.source_smoke_amount,
                "pyro 3D explosion should boost smoke during the impulse window");
        require(explosion_active_gpu.front().velocity_strength[3] >
                    explosion_config.source_velocity_strength,
                "pyro 3D explosion should boost force during the impulse window");
        const std::vector<pyro::Pyro3DSourceGpu> explosion_shell_gpu = pyro::update_pyro_3d_sources(
            explosion_sources, explosion_config,
            {
                .delta_seconds = explosion_config.fixed_delta_seconds,
                .elapsed_seconds = 2.5 + explosion_config.explosion_duration_seconds * 0.72,
                .frame_index = 2,
            });
        require(explosion_shell_gpu.front().position_radius[3] >
                    explosion_active_gpu.front().position_radius[3],
                "pyro 3D explosion should expand the source radius across the impulse");
        require(explosion_shell_gpu.front().material_amount[0] >
                    explosion_active_gpu.front().material_amount[0],
                "pyro 3D explosion should shift from flash to smoke shell");
        require(explosion_shell_gpu.front().material_amount[2] <
                    explosion_active_gpu.front().material_amount[2],
                "pyro 3D explosion should fade flame after the initial flash");
        const std::vector<pyro::Pyro3DSourceGpu> explosion_pause_gpu =
            pyro::update_pyro_3d_sources(explosion_sources, explosion_config,
                                         {
                                             .delta_seconds = explosion_config.fixed_delta_seconds,
                                             .elapsed_seconds = 2.75,
                                             .frame_index = 3,
                                         });
        require(explosion_pause_gpu.front().material_amount[0] == 0.0F,
                "pyro 3D explosion should pause smoke between impulses");
        require(explosion_pause_gpu.front().velocity_strength[3] == 0.0F,
                "pyro 3D explosion should pause force between impulses");

        require(pyro::pyro_3d_headless_frame_count(run_config.common) == 120,
                "pyro 3D headless PNG should default to a settled simulation frame");
        run_config.common.frames = 8;
        require(pyro::pyro_3d_headless_frame_count(run_config.common) == 8,
                "pyro 3D headless frame count should honor explicit frames");
        const cubey::FrameTiming fixed_timing = pyro::fixed_pyro_3d_headless_timing(fire_config, 5);
        require(fixed_timing.frame_index == 5,
                "pyro 3D fixed headless timing should preserve frame index");
        require(fixed_timing.delta_seconds ==
                    static_cast<double>(static_cast<float>(fire_config.fixed_delta_seconds)),
                "pyro 3D fixed headless timing should use fixed dt");

        pyro::Pyro3DConfig rolling_clock_config = default_fire_config;
        require(pyro::pyro_3d_uses_solver_time_clock(rolling_clock_config),
                "modern Fire burners should use the solver clock");
        double thirty_fps_solver_time = 0.0;
        double sixty_fps_solver_time = 0.0;
        bool mismatched_capture_rates_match = true;
        for (std::uint32_t frame = 0; frame < 384U; ++frame) {
            const std::uint64_t simulation_frame = static_cast<std::uint64_t>(frame) + 1U;
            const cubey::FrameTiming thirty_fps_timing = pyro::pyro_3d_solver_clock_timing(
                rolling_clock_config,
                {
                    .delta_seconds = 1.0 / 30.0,
                    .elapsed_seconds = static_cast<double>(simulation_frame) / 30.0,
                    .frame_index = simulation_frame,
                },
                thirty_fps_solver_time, true);
            const cubey::FrameTiming sixty_fps_timing = pyro::pyro_3d_solver_clock_timing(
                rolling_clock_config,
                {
                    .delta_seconds = 1.0 / 60.0,
                    .elapsed_seconds = static_cast<double>(simulation_frame) / 60.0,
                    .frame_index = simulation_frame,
                },
                sixty_fps_solver_time, true);
            mismatched_capture_rates_match =
                mismatched_capture_rates_match &&
                thirty_fps_timing.elapsed_seconds == sixty_fps_timing.elapsed_seconds;
        }
        require(mismatched_capture_rates_match && std::abs(thirty_fps_solver_time - 6.4) < 1.0e-12,
                "30 and 60 fps modern Fire captures should share the exact double solver clock");

        double sixty_frame_solver_time = 0.0;
        for (std::uint32_t frame = 0; frame < 60U; ++frame) {
            static_cast<void>(pyro::pyro_3d_solver_clock_timing(
                rolling_clock_config,
                {
                    .delta_seconds = 1.0 / 60.0,
                    .elapsed_seconds = static_cast<double>(frame + 1U) / 60.0,
                    .frame_index = static_cast<std::uint64_t>(frame) + 1U,
                },
                sixty_frame_solver_time, true));
        }
        const cubey::FrameTiming sixty_frame_png_timing =
            pyro::fixed_pyro_3d_headless_timing(rolling_clock_config, 60U);
        require(std::abs(sixty_frame_solver_time - 1.0) < 1.0e-12 &&
                    sixty_frame_png_timing.elapsed_seconds ==
                        static_cast<double>(
                            static_cast<float>(rolling_clock_config.fixed_delta_seconds)) *
                            60.0 &&
                    std::abs(sixty_frame_solver_time - sixty_frame_png_timing.elapsed_seconds) <
                        1.0e-6,
                "60 fps modern Fire video should remain continuous with fixed-step PNG timing");
        const cubey::FrameTiming paused_timing = pyro::pyro_3d_solver_clock_timing(
            rolling_clock_config,
            {.delta_seconds = 1.0 / 30.0, .elapsed_seconds = 99.0, .frame_index = 61U},
            sixty_frame_solver_time, false);
        require(paused_timing.elapsed_seconds == sixty_frame_solver_time,
                "paused modern Fire should hold its solver clock");
        double reset_solver_time = 0.0;
        const cubey::FrameTiming restarted_timing = pyro::pyro_3d_solver_clock_timing(
            rolling_clock_config,
            {.delta_seconds = 1.0 / 30.0, .elapsed_seconds = 99.0, .frame_index = 1U},
            reset_solver_time, true);
        require(restarted_timing.elapsed_seconds == rolling_clock_config.fixed_delta_seconds,
                "reset modern Fire should restart on its first solver step");
        rolling_clock_config.fire_burner = pyro::FireBurner::CompactDraft;
        require(pyro::pyro_3d_uses_solver_time_clock(rolling_clock_config),
                "Compact Draft should use the same solver clock as Rolling");
        rolling_clock_config.fire_burner = pyro::FireBurner::Classic;
        require(!pyro::pyro_3d_uses_solver_time_clock(rolling_clock_config),
                "Classic Fire should preserve its existing elapsed-time clock");
        double classic_elapsed_seconds = 0.0;
        const cubey::FrameTiming classic_wall_timing = pyro::pyro_3d_solver_clock_timing(
            rolling_clock_config,
            {.delta_seconds = 1.0 / 30.0, .elapsed_seconds = 4.0, .frame_index = 120U},
            classic_elapsed_seconds, true);
        require(classic_wall_timing.elapsed_seconds == 4.0 && classic_elapsed_seconds == 0.0,
                "Classic Fire should retain the incoming elapsed-time clock");
        require(!pyro::pyro_3d_uses_solver_time_clock(explosion_config),
                "Explosion should preserve its existing elapsed-time clock");
        double explosion_elapsed_seconds = 0.0;
        const cubey::FrameTiming explosion_wall_timing = pyro::pyro_3d_solver_clock_timing(
            explosion_config,
            {.delta_seconds = 1.0 / 30.0, .elapsed_seconds = 8.0, .frame_index = 240U},
            explosion_elapsed_seconds, true);
        require(explosion_wall_timing.elapsed_seconds == 8.0 && explosion_elapsed_seconds == 0.0,
                "Explosion should retain the incoming elapsed-time clock");

        const pyro::Pyro3DProjectConfig parsed_fire_defaults =
            parse_project({"fire_3d"}, pyro::Pyro3DMode::Fire);
        const pyro::Pyro3DProjectConfig parsed_explosion_defaults =
            parse_project({"explosion_3d"}, pyro::Pyro3DMode::Explosion);
        require(parsed_fire_defaults.simulation.mode == pyro::Pyro3DMode::Fire,
                "fire parser should bind fire mode into the shared runtime product");
        require(parsed_explosion_defaults.simulation.mode == pyro::Pyro3DMode::Explosion,
                "explosion parser should bind explosion mode into the shared runtime product");
        require(!parsed_fire_defaults.simulation.refined_optics &&
                    !parsed_fire_defaults.simulation.ray_skipping,
                "Fire should retain its original rendering defaults");
        const auto refined = parse_project(
            {"explosion_3d", "--pyro-tall-domain", "--grid-width", "160", "--grid-height", "208",
             "--grid-depth", "200"},
            pyro::Pyro3DMode::Explosion).simulation;
        require(refined.refined_optics && refined.ray_skipping && refined.raymarch_steps == 256U &&
                    refined.shadow_steps == 96U && refined.shadow_grid_width == 160U &&
                    refined.shadow_grid_height == 208U && refined.shadow_grid_depth == 200U,
                "refined optics should match the resolved material grid and set independent rates");
        const auto legacy = parse_project(
            {"explosion_3d", "--no-explosion-refined-optics"}, pyro::Pyro3DMode::Explosion).simulation;
        require(!legacy.refined_optics && !legacy.ray_skipping && legacy.raymarch_steps == 128U &&
                    legacy.shadow_steps == 64U && legacy.shadow_grid_width == 64U,
                "legacy optics should restore the previous rendering defaults");
        const auto legacy_with_skipping = parse_project(
            {"explosion_3d", "--no-explosion-refined-optics", "--pyro-ray-skipping"},
            pyro::Pyro3DMode::Explosion).simulation;
        const auto refined_without_skipping = parse_project(
            {"explosion_3d", "--no-pyro-ray-skipping"}, pyro::Pyro3DMode::Explosion).simulation;
        require(!legacy_with_skipping.refined_optics && legacy_with_skipping.ray_skipping &&
                    refined_without_skipping.refined_optics && !refined_without_skipping.ray_skipping,
                "explicit ray skipping controls should override each optics default");
        const auto refined_override = parse_project(
            {"explosion_3d", "--explosion-refined-optics", "--pyro-tall-domain", "--shadow-grid-depth",
             "96", "--shadow-steps", "192"},
            pyro::Pyro3DMode::Explosion).simulation;
        require(refined_override.shadow_grid_height == refined_override.grid_height &&
                    refined_override.shadow_grid_depth == 96U &&
                    refined_override.shadow_steps == 192U,
                "refined optics should respect explicit shadow dimensions and rates");
        require(parsed_fire_defaults.simulation.explosion_smoke_expansion_per_second == 0.0F &&
                    parsed_explosion_defaults.simulation.explosion_smoke_expansion_per_second ==
                        0.0F,
                "Fire and Explosion parsed defaults should disable hot-smoke expansion");
        const pyro::Pyro3DProjectConfig hot_smoke_cli = parse_project(
            {"explosion_3d", "--explosion-smoke-expansion", "3.25"}, pyro::Pyro3DMode::Explosion);
        const pyro::Pyro3DProjectConfig hot_smoke_set = parse_project(
            {"explosion_3d", "--set", "pyro.explosion_smoke_expansion_per_second=1.75"},
            pyro::Pyro3DMode::Explosion);
        require(hot_smoke_cli.pyro.explosion_smoke_expansion_per_second == 3.25F &&
                    hot_smoke_cli.simulation.explosion_smoke_expansion_per_second == 3.25F &&
                    hot_smoke_set.simulation.explosion_smoke_expansion_per_second == 1.75F,
                "hot-smoke expansion should resolve from CLI and reflected config values");
        for (const auto invalid : std::array<std::string_view, 3>{"-0.1", "nan", "inf"}) {
            bool rejected = false;
            try {
                static_cast<void>(parse_project(
                    {"explosion_3d", "--explosion-smoke-expansion", std::string{invalid}},
                    pyro::Pyro3DMode::Explosion));
            } catch (const std::runtime_error&) {
                rejected = true;
            }
            require(rejected,
                    "run config should reject negative and nonfinite hot-smoke expansion values");
        }
        require(parsed_fire_defaults.simulation.source_count == 1U &&
                    parsed_explosion_defaults.simulation.source_count ==
                        pyro::kDefaultExplosion3DSourceCount,
                "shared parser should preserve distinct fire and explosion defaults");
        require(!parsed_fire_defaults.capture.camera_distance.has_value() &&
                    !parsed_fire_defaults.capture.target_height.has_value() &&
                    !parsed_fire_defaults.capture.video_orbit_degrees.has_value() &&
                    !parsed_explosion_defaults.capture.camera_distance.has_value() &&
                    !parsed_explosion_defaults.capture.target_height.has_value() &&
                    !parsed_explosion_defaults.capture.video_orbit_degrees.has_value(),
                "shared pyro capture controls should remain omitted by default");
        const pyro::Pyro3DProjectConfig fixed_fire_capture =
            parse_project({"fire_3d", "--capture-video-orbit-degrees", "0",
                           "--capture-camera-distance", "2.10", "--capture-target-height", "0.9"},
                          pyro::Pyro3DMode::Fire);
        const pyro::Pyro3DProjectConfig fixed_explosion_capture =
            parse_project({"explosion_3d", "--set", "pyro.capture.video_orbit_degrees=0", "--set",
                           "pyro.capture.camera_distance=2.10"},
                          pyro::Pyro3DMode::Explosion);
        require(fixed_fire_capture.capture.video_orbit_degrees == 0.0F &&
                    fixed_fire_capture.capture.target_height == 0.9F &&
                    fixed_fire_capture.capture.camera_distance == 2.10F &&
                    fixed_explosion_capture.capture.video_orbit_degrees == 0.0F &&
                    fixed_explosion_capture.capture.camera_distance == 2.10F,
                "fire and explosion should share fixed capture framing options");
        bool rejected_capture_orbit = false;
        try {
            static_cast<void>(parse_project({"fire_3d", "--capture-video-orbit-degrees", "180.1"},
                                            pyro::Pyro3DMode::Fire));
        } catch (const std::runtime_error&) {
            rejected_capture_orbit = true;
        }
        require(rejected_capture_orbit, "pyro capture orbit should reject unbounded degrees");
        bool rejected_capture_distance = false;
        try {
            static_cast<void>(parse_project({"fire_3d", "--capture-camera-distance", "80.01"},
                                            pyro::Pyro3DMode::Fire));
        } catch (const std::runtime_error&) {
            rejected_capture_distance = true;
        }
        require(rejected_capture_distance,
                "pyro capture camera should reject distances above the controller maximum");

        const auto detailed = parse_project({"fire_3d", "--pyro-coarse-flow", "--pyro-tall-domain",
                                             "--pyro-ray-skipping", "--grid-width", "256",
                                             "--grid-height", "512", "--grid-depth", "256"},
                                            pyro::Pyro3DMode::Fire)
                                  .simulation;
        require(detailed.coarse_flow && detailed.ray_skipping && detailed.tall_domain &&
                    detailed.grid_width == 256 && detailed.grid_height == 512 &&
                    detailed.grid_depth == 256 && detailed.shadow_grid_height == 128,
                "high detail should keep independent material, flow and shadow settings");
        const auto tall =
            parse_project({"fire_3d", "--pyro-tall-domain"}, pyro::Pyro3DMode::Fire).simulation;
        require(tall.grid_height == 256 && !tall.ray_skipping && !tall.coarse_flow,
                "the tall domain should also support dense rendering and flow");
        const auto skipping = parse_project({"fire_3d", "--fire-burner", "classic",
                                             "--pyro-ray-skipping", "--grid-width", "35"},
                                            pyro::Pyro3DMode::Fire)
                                  .simulation;
        require(skipping.ray_skipping && !skipping.coarse_flow && !skipping.tall_domain,
                "ray skipping should support partial edge bricks on the original grid");
        bool rejected_odd_flow = false;
        try {
            static_cast<void>(parse_project({"fire_3d", "--pyro-coarse-flow", "--grid-depth", "35"},
                                            pyro::Pyro3DMode::Fire));
        } catch (const std::runtime_error&) {
            rejected_odd_flow = true;
        }
        require(rejected_odd_flow, "half-resolution flow requires pairs of material voxels");

        using Backdrop = pyro::Pyro3DBackdrop;
        for (const auto mode : {pyro::Pyro3DMode::Fire, pyro::Pyro3DMode::Explosion}) {
            const auto app = mode == pyro::Pyro3DMode::Fire ? "fire_3d" : "explosion_3d";
            const auto defaults = parse_project({app}, mode);
            const auto plain = parse_project({app, "--pyro-plain-sky"}, mode);
            const auto scene = pyro::pyro_3d_backdrop(mode, true, false, defaults.plain_sky);
            require(scene ==
                        (mode == pyro::Pyro3DMode::Fire ? Backdrop::Studio : Backdrop::SoftSky),
                    "each scene should use its own backdrop by default");
            require(
                pyro::pyro_3d_backdrop(mode, true, false, plain.plain_sky) == Backdrop::Sky &&
                    pyro::pyro_3d_backdrop(mode, true, true, false) == Backdrop::Sky &&
                    pyro::pyro_3d_backdrop(mode, false, false, true) == Backdrop::Static,
                "plain sky, terrain and static lighting should retain their original backdrops");
        }
        require(pyro::pyro_3d_draws_sky(Backdrop::Sky) &&
                    pyro::pyro_3d_draws_sky(Backdrop::SoftSky) &&
                    !pyro::pyro_3d_draws_sky(Backdrop::Studio) &&
                    !pyro::pyro_3d_draws_sky(Backdrop::Static),
                "only visible sky backdrops should draw the atmosphere and moon");

        pyro::Pyro3DProjectConfig parity_fire;
        pyro::Pyro3DProjectConfig parity_explosion;
        const cubey::config::Schema fire_schema = pyro::pyro_3d_project_config_schema(parity_fire);
        const cubey::config::Schema explosion_schema =
            pyro::pyro_3d_project_config_schema(parity_explosion, pyro::Pyro3DMode::Explosion);
        require(fire_schema.find("pyro.fire_burner") && !explosion_schema.find("pyro.fire_burner"),
                "only Fire should advertise burner presets");
        require(fire_schema.find("pyro.firelight") && !explosion_schema.find("pyro.firelight") &&
                    !default_fire_config.firelight && !default_explosion_config.firelight,
                "local firelight should be opt-in and available only in Fire");
        const auto* airflow_option = fire_schema.find("pyro.airflow_width");
        require(airflow_option && !explosion_schema.find("pyro.airflow_width") &&
                    airflow_option->cli_name == "--pyro-airflow-width" &&
                    airflow_option->group_path == "Fire 3D" && airflow_option->range.has_min &&
                    airflow_option->range.has_max &&
                    airflow_option->range.min == pyro::kMinimumPyroAirflowWidth &&
                    airflow_option->range.max == pyro::kMaximumPyroAirflowWidth,
                "airflow width should expose a Fire-only bounded CLI option");
        constexpr std::array<std::string_view, 5> explosion_only_options{
            "pyro.refined_optics", "pyro.domain_width", "pyro.no_lateral_render_fade",
            "pyro.optical_step",
            "pyro.explosion_smoke_expansion_per_second"};
        for (const auto path : explosion_only_options) {
            require(explosion_schema.find(path) && !fire_schema.find(path),
                    "Explosion-specific controls should only appear in Explosion");
        }
        const auto* hot_smoke_option =
            explosion_schema.find("pyro.explosion_smoke_expansion_per_second");
        require(hot_smoke_option && hot_smoke_option->cli_name == "--explosion-smoke-expansion" &&
                    hot_smoke_option->label == "Hot-smoke expansion" &&
                    hot_smoke_option->group_path == "Explosion 3D" &&
                    hot_smoke_option->range.has_min && hot_smoke_option->range.min == 0.0 &&
                    !hot_smoke_option->range.has_max,
                "hot-smoke expansion should expose Explosion-only nonnegative CLI metadata");
        require(fire_schema.options().size() - 3U ==
                    explosion_schema.options().size() - explosion_only_options.size(),
                "Fire and Explosion should expose the same shared option count");
        for (const auto& explosion_option : explosion_schema.options()) {
            if (std::ranges::find(explosion_only_options, explosion_option.path) !=
                explosion_only_options.end()) {
                continue;
            }
            const auto* fire_option = fire_schema.find(explosion_option.path);
            require(fire_option && fire_option->cli_name == explosion_option.cli_name &&
                        fire_option->negative_cli_name == explosion_option.negative_cli_name &&
                        fire_option->type == explosion_option.type &&
                        fire_option->enum_values == explosion_option.enum_values,
                    "shared pyro schema metadata should remain identical");
        }
        const auto compact =
            parse_project({"fire_3d", "--fire-burner", "compact-draft", "--pyro-firelight",
                           "--pyro-soot", "8", "--set", "pyro.tall_domain=false"},
                          pyro::Pyro3DMode::Fire)
                .simulation;
        require(compact.fire_burner == pyro::FireBurner::CompactDraft && compact.firelight &&
                    !compact.tall_domain && compact.source_smoke_amount == 8.0F &&
                    compact.source_radius == 0.11F,
                "explicit options must override the compact burner defaults");
        const auto tight =
            parse_project({"fire_3d", "--fire-burner", "spiral-tight"}, pyro::Pyro3DMode::Fire)
                .simulation;
        const auto wide = parse_project({"fire_3d", "--set", "pyro.fire_burner=spiral-wide"},
                                        pyro::Pyro3DMode::Fire)
                              .simulation;
        require(tight.fire_burner == pyro::FireBurner::SpiralTight &&
                    wide.fire_burner == pyro::FireBurner::SpiralWide && tight.tall_domain &&
                    wide.tall_domain && pyro::pyro_3d_uses_solver_time_clock(tight) &&
                    pyro::pyro_3d_uses_solver_time_clock(wide),
                "spiral burners should select distinct presets with tall domains and solver time");
        require(skipping.fire_burner == pyro::FireBurner::Classic &&
                    skipping.obstacle_radius == pyro::kDefaultFire3DObstacleRadius &&
                    default_fire_config.tall_domain && !default_explosion_config.tall_domain,
                "classic should recall the original cube and sphere");

        const std::filesystem::path layered_path =
            std::filesystem::temp_directory_path() / "cubey-pyro-3d-config-layering.json";
        {
            std::ofstream file(layered_path);
            file
                << R"({"grid":{"width":32,"height":28,"depth":24},"pyro":{"sources":2,"source_radius":0.07},"pbr":{"environment_source":"atmosphere"}})";
        }
        const pyro::Pyro3DProjectConfig layered =
            parse_project({"fire_3d", "--config", layered_path.string(), "--grid-width", "40",
                           "--pyro-sources", "3", "--set", "grid.height=36", "--set",
                           "pyro.source_radius=0.091", "--set", "pbr.environment_source=static"},
                          pyro::Pyro3DMode::Fire);
        require(layered.grid.width == 40U && layered.grid.height == 36U &&
                    layered.grid.depth == 24U,
                "Pyro parser should layer file, named, and --set grid values in order");
        require(layered.simulation.source_count == 3U && layered.simulation.source_radius == 0.091F,
                "Pyro parser should layer file, named, and --set project values in order");
        require(layered.pbr.environment_source == "static",
                "Pyro parser should let deferred --set override named environment source");
        std::filesystem::remove(layered_path);

        const std::filesystem::path template_path =
            std::filesystem::temp_directory_path() / "cubey-pyro-3d-config-template.json";
        static_cast<void>(
            parse_project({"fire_3d", "--write-config-template", template_path.string()},
                          pyro::Pyro3DMode::Fire));
        {
            std::ifstream file(template_path);
            nlohmann::json template_document;
            file >> template_document;
            require(
                template_document.contains("pyro") && template_document.contains("grid") &&
                    template_document.at("pyro").at("capture").contains("camera_distance") &&
                    template_document.at("pyro").at("capture").contains("video_orbit_degrees") &&
                    template_document.contains("atmosphere") &&
                    !template_document.contains("ocean") && !template_document.contains("planet"),
                "Pyro template should contain only shared host/environment and Pyro scope");
        }
        std::filesystem::remove(template_path);

        const std::filesystem::path unrelated_path =
            std::filesystem::temp_directory_path() / "cubey-pyro-3d-unrelated.json";
        {
            std::ofstream file(unrelated_path);
            file << R"({"ocean":{"map_size":128}})";
        }
        bool rejected_unrelated_key = false;
        try {
            static_cast<void>(parse_project({"fire_3d", "--config", unrelated_path.string()},
                                            pyro::Pyro3DMode::Fire));
        } catch (const std::runtime_error&) {
            rejected_unrelated_key = true;
        }
        std::filesystem::remove(unrelated_path);
        require(rejected_unrelated_key, "Pyro parser should reject unrelated project config keys");

        bool rejected_manual_sun_in_solar_mode = false;
        try {
            static_cast<void>(
                parse_project({"fire_3d", "--time-of-day-mode", "solar", "--sun-elevation", "10"},
                              pyro::Pyro3DMode::Fire));
        } catch (const std::runtime_error&) {
            rejected_manual_sun_in_solar_mode = true;
        }
        require(rejected_manual_sun_in_solar_mode,
                "Pyro parser should retain atmosphere manual-sun validation");
        bool rejected_invalid_cloud_samples = false;
        try {
            static_cast<void>(
                parse_project({"fire_3d", "--cloud-view-samples", "3"}, pyro::Pyro3DMode::Fire));
        } catch (const std::runtime_error&) {
            rejected_invalid_cloud_samples = true;
        }
        require(rejected_invalid_cloud_samples,
                "Pyro parser should retain shared cloud option validators");

        cubey::host::CommonRunConfig profiling_common;
        profiling_common.headless = true;
        profiling_common.profile_diagnostics = true;
        profiling_common.profile_diagnostic_interval = 7U;
        const pyro::Pyro3DConfig profiling_config =
            pyro::pyro_3d_config_from_options({}, {}, pyro::Pyro3DMode::Fire, profiling_common);
        require(profiling_config.headless && profiling_config.profile_diagnostics &&
                    profiling_config.profile_diagnostic_interval == 7U,
                "Pyro converter should sync canonical common profiling and headless state");
        bool rejected_windowed_profiling = false;
        profiling_common.headless = false;
        try {
            static_cast<void>(pyro::pyro_3d_config_from_options({}, {}, pyro::Pyro3DMode::Fire,
                                                                profiling_common));
        } catch (const std::runtime_error&) {
            rejected_windowed_profiling = true;
        }
        require(rejected_windowed_profiling,
                "Pyro profile diagnostics should require headless mode");

        bool rejected_invalid_explosion_interval = false;
        try {
            pyro::Pyro3DStartupOptions invalid_options;
            invalid_options.explosion_interval_seconds = 0.0F;
            static_cast<void>(pyro::pyro_3d_config_from_options({}, invalid_options,
                                                                pyro::Pyro3DMode::Explosion));
        } catch (const std::runtime_error&) {
            rejected_invalid_explosion_interval = true;
        }
        require(rejected_invalid_explosion_interval,
                "Pyro converter should reject nonpositive explosion intervals");
        bool rejected_invalid_explosion_duration = false;
        try {
            pyro::Pyro3DStartupOptions invalid_options;
            invalid_options.explosion_interval_seconds = 0.5F;
            invalid_options.explosion_duration_seconds = 0.75F;
            static_cast<void>(pyro::pyro_3d_config_from_options({}, invalid_options,
                                                                pyro::Pyro3DMode::Explosion));
        } catch (const std::runtime_error&) {
            rejected_invalid_explosion_duration = true;
        }
        require(rejected_invalid_explosion_duration,
                "Pyro converter should reject explosion durations longer than intervals");

        const std::filesystem::path source_dir = CUBEY_PYRO_3D_SOURCE_DIR;
        const std::string commands_source = read_text_file(source_dir / "pyro_3d_commands.cpp");
        const std::string advect_shader =
            read_text_file(source_dir / "shaders" / "pyro_3d_advect.comp");
        const std::string advect_correct_shader =
            read_text_file(source_dir / "shaders" / "pyro_3d_advect_correct.comp");
        const std::string combustion_shader =
            read_text_file(source_dir / "shaders" / "pyro_3d_combust.comp");
        const std::string divergence_shader =
            read_text_file(source_dir / "shaders" / "pyro_3d_divergence.comp");
        const std::string pressure_shader =
            read_text_file(source_dir / "shaders" / "pyro_3d_pressure.comp");
        const std::string projection_shader =
            read_text_file(source_dir / "shaders" / "pyro_3d_projection.comp");
        const std::string raymarch_shader =
            read_text_file(source_dir / "shaders" / "pyro_3d_raymarch.frag");
        const std::string domain_shader =
            read_text_file(source_dir / "shaders" / "pyro_3d_domain.glsl");
        const std::string shadow_shader =
            read_text_file(source_dir / "shaders" / "pyro_3d_shadow.comp");
        const std::string app_source = read_text_file(source_dir / "pyro_3d_app.cpp");
        const std::string gpu_resources_source =
            read_text_file(source_dir / "pyro_3d_gpu_resources.cpp");
        const std::string cmake_source =
            read_text_file(source_dir / ".." / ".." / "CMakeLists.txt");
        require(count_occurrences(commands_source,
                                  "static_cast<float>(static_cast<std::uint32_t>(config.mode))") >=
                    2,
                "pyro 3D commands should pass mode to simulation and render push constants");
        require_contains(commands_source,
                         "explosion_domain_width_render_flags(config.domain_width)",
                         "render flags should encode supported Explosion domain widths");
        require_contains(commands_source,
                         "return width_tick << kExplosionDomainWidthTickFlagShift",
                         "render flags should preserve the exact intermediate width tick");
        require_contains(commands_source, "return 16U", "1.5 should keep its legacy render flag");
        require_contains(commands_source, "return 128U",
                         "2.125 should keep its legacy render flag");
        require_contains(raymarch_shader, "& 128) != 0 ? 2.125",
                         "domain-study raymarch should map the 2.125 render flag to its bounds");
        require_contains(raymarch_shader,
                         "float(PYRO_DOMAIN_WIDTH_TICK) / 16.0",
                         "domain-study raymarch should decode exact intermediate width ticks");
        require_contains(gpu_resources_source,
                         "const bool domain_study = config.domain_width != 1.0F",
                         "every non-unit Explosion width should select domain-study shaders");
        require_contains(gpu_resources_source,
                         "std::bit_cast<std::uint32_t>(config.domain_width)",
                         "resource shape should distinguish supported Explosion domain widths");
        require_contains(domain_shader, "float low = (1.0 - PYRO_DOMAIN_WIDTH) * 0.5",
                         "domain-study bounds should stay centered around the authored origin");
        require_contains(advect_shader, "previous_uv",
                         "pyro 3D advection shader should keep backtraced advection");
        require_contains(advect_correct_shader, "limited_density",
                         "pyro 3D correction shader should clamp corrected density");
        require_contains(combustion_shader, "apply_combustion",
                         "pyro 3D combustion shader should run the fire model");
        require_contains(combustion_shader, "spent_flame * 0.085",
                         "pyro 3D combustion shader should convert cooled flame into soot");
        require_contains(combustion_shader, "fire_mode",
                         "pyro 3D combustion shader should branch on pyro mode");
        require_contains(combustion_shader, "apply_explosion_dissipation",
                         "pyro 3D combustion shader should cool direct explosion flames");
        require_contains(combustion_shader, "smoke_mask * 0.72",
                         "pyro 3D combustion shader should keep explosion smoke turbulent");
        require_contains(divergence_shader, "pyro_expansion",
                         "pyro 3D divergence shader should apply pyro expansion");
        require_contains(advect_shader, "inside_obstacle",
                         "pyro 3D advection shader should clear the obstacle volume");
        require_contains(divergence_shader, "inside_obstacle_coord",
                         "pyro 3D divergence shader should treat the obstacle as solid");
        require_contains(pressure_shader, "pressure_neighbor_or_center",
                         "pyro 3D pressure shader should use solid boundary pressure");
        require_contains(projection_shader, "pressure_neighbor_or_center",
                         "pyro 3D projection shader should use solid boundary pressure");
        require_contains(raymarch_shader, "ray_sphere_intersection",
                         "pyro 3D raymarch shader should render the ball obstacle");
        require_contains(raymarch_shader, "cubey/color_space.glsl",
                         "pyro 3D raymarch shader should use shared color conversion");
        require_contains(raymarch_shader, "cubey/environment_lighting.glsl",
                         "pyro 3D raymarch shader should use shared environment lighting");
        require_contains(raymarch_shader, "layout(set = 1, binding = 0)",
                         "pyro 3D raymarch shader should bind environment lighting uniforms");
        require_contains(raymarch_shader, "style_options",
                         "pyro 3D raymarch shader should expose render style controls");
        require_contains(raymarch_shader, "color_options",
                         "pyro 3D raymarch shader should expose palette controls");
        require_contains(raymarch_shader, "display_transform",
                         "pyro 3D raymarch shader should apply exposure display transform");
        require_contains(raymarch_shader, "cubey_env_exposure",
                         "pyro 3D raymarch shader should use resolved shared exposure");
        require_contains(raymarch_shader, "cubey_env_primary_light(",
                         "pyro 3D raymarch lighting should use shared environment light");
        require_contains(raymarch_shader, "soot_signal",
                         "pyro 3D raymarch shader should darken smoke as soot dominates");
        require_contains(raymarch_shader, "flame_height",
                         "pyro 3D raymarch shader should fade flame emission into upper smoke");
        require_contains(raymarch_shader, "explosion_render_mode",
                         "pyro 3D raymarch shader should keep explosion flash separate from fire");
        require_contains(raymarch_shader, "external_background_enabled",
                         "pyro 3D raymarch shader should composite over direct backgrounds");
        require_contains(raymarch_shader, "scene_depth_texture",
                         "pyro 3D raymarch should consume opaque scene depth");
        require_contains(raymarch_shader, "far_t = min(far_t, scene_ray_distance(direction))",
                         "pyro 3D raymarch should stop at terrain and other scene geometry");
        require_contains(raymarch_shader, "external_background ? 0.0",
                         "pyro 3D should not reveal its empty volume bounds over terrain");
        require_contains(shadow_shader, "light_transmittance",
                         "pyro 3D shadow shader should retain shadow raymarching");
        require_contains(shadow_shader, "cubey/environment_lighting.glsl",
                         "pyro 3D shadow shader should use shared environment lighting");
        require_contains(shadow_shader, "cubey_env_primary_light_direction",
                         "pyro 3D shadow rays should follow the shared environment light");
        require_contains(commands_source, "environment_descriptor_set(frame_slot_index)",
                         "pyro 3D commands should bind per-frame environment descriptors");
        require_contains(commands_source, "atmosphere_background_descriptor_set",
                         "pyro 3D commands should draw the direct atmosphere background");
        require_contains(commands_source, "RenderGraphFrameExecutor",
                         "pyro 3D presentation should use the shared render graph executor");
        require_contains(commands_source, "pyro terrain shadow",
                         "pyro 3D terrain should declare its cached shadow pass");
        require_contains(commands_source, "terrain->record_surface_draws",
                         "pyro 3D scene depth should include the shared terrain surface");
        require_contains(gpu_resources_source, "EnvironmentLightingUniforms",
                         "pyro 3D GPU resources should allocate environment lighting uniforms");
        require_contains(gpu_resources_source, "AtmosphereBackgroundFrameMaterialConfig",
                         "pyro 3D GPU resources should create atmosphere background descriptors");
        require_contains(gpu_resources_source, "atmosphere_background_.create_pipeline",
                         "pyro 3D GPU resources should create the atmosphere background pipeline");
        require_contains(cmake_source, "sky/celestial_body.vert",
                         "pyro 3D build should compile the shared celestial body vertex shader");
        require_contains(cmake_source, "sky/celestial_body.frag",
                         "pyro 3D build should compile the shared celestial body fragment shader");
        require_contains(gpu_resources_source, "CelestialBodyFrameMaterialConfig",
                         "pyro 3D should create the shared geometry moon frame material");
        require_contains(gpu_resources_source, "lunar_surface_sampler",
                         "pyro 3D moon geometry should bind the visible moon surface map");
        require_contains(gpu_resources_source, "CelestialBodyDepthMode::None",
                         "pyro 3D moon geometry should render as a no-depth sky backdrop");
        require_contains(commands_source, "moon_body_frame().record_draw",
                         "pyro 3D commands should draw moon geometry inside the scene pass");
        require_contains(gpu_resources_source, "ComputePipelineResourceConfig",
                         "pyro 3D shadow pipeline should support multiple descriptor sets");
        require_contains(app_source, "draw_atmosphere_environment_controls",
                         "pyro 3D should expose shared environment controls");
        require_contains(app_source, "prepare_raster_terrain_backdrop_product",
                         "pyro 3D should prepare terrain through the shared raster adapter");
        require_contains(app_source, "TerrainBackdropRuntime",
                         "pyro 3D should use the shared terrain runtime");
        require_contains(app_source, "kTerrainVolumeClearanceM = 0.10F",
                         "pyro 3D terrain should retain clearance below the volume");
        require_contains(app_source, "kVolumeHalfExtentM + kTerrainVolumeClearanceM",
                         "pyro 3D terrain placement should account for the volume half-height");
        require_contains(cmake_source, "cubey_terrain_backdrop_shader_sources",
                         "pyro 3D should compile the shared terrain shader set");
        require_contains(app_source, "create_atmosphere_background_cached_textures",
                         "pyro 3D should reuse shared cached atmosphere background atlases");
        require_contains(app_source, "upload_atmosphere_background",
                         "pyro 3D should upload direct atmosphere background uniforms");
        require_contains(app_source, "environment.render_moon_disk = false",
                         "pyro 3D atmosphere background should suppress the inline moon disk");
        require_contains(app_source, "upload_moon_body",
                         "pyro 3D should upload geometry moon uniforms");
        require_contains(app_source, "resolved_render_exposure",
                         "pyro 3D should combine shared exposure with the project render bias");
    } catch (const std::exception& error) {
        std::fprintf(stderr, "pyro_3d_config_tests: %s\n", error.what());
        return 1;
    }

    return 0;
}
