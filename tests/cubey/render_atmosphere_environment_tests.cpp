#include <cubey/render/atmosphere_background_frame.h>
#include <cubey/render/atmosphere_environment.h>
#include <cubey/render/atmosphere_reflection_probe.h>

#include <cubey/core/math.h>

#include "source_file_test_helpers.h"

#include <cmath>
#include <filesystem>
#include <numbers>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void require_near(float actual, float expected, float tolerance, const char* message) {
    if (std::abs(actual - expected) > tolerance) {
        throw std::runtime_error(message);
    }
}

} // namespace

void test_atmosphere_environment_packs_frame_uniforms() {
    require(sizeof(cubey::render::AtmosphereEnvironmentFrameUniforms) == sizeof(float) * 68U,
            "atmosphere environment frame uniforms should keep the shader vec4 layout size");

    cubey::render::AtmosphereEnvironmentConfig config;
    config.sun_elevation_degrees = 30.0F;
    config.sun_azimuth_degrees = 90.0F;
    config.night_sky.camera_visual_mode = true;
    config.moon.enabled = false;
    config.moon.disk_intensity = 0.5F;
    config.time_of_day.latitude_degrees = 42.0F;
    config.camera_altitude_km = 2.0F;
    config.render_moon_disk = false;
    config.rayleigh_density_scale = 1.25F;
    config.mie_density_scale = 0.75F;
    config.ozone_density_scale = 1.50F;

    const cubey::math::Vec3 sun = cubey::render::atmosphere_environment_sun_direction(config);
    require_near(sun.x, std::cos(cubey::render::atmosphere_environment_degrees_to_radians(30.0F)),
                 0.0001F, "atmosphere environment sun direction should resolve azimuth around Y");
    require_near(sun.y, 0.5F, 0.0001F,
                 "atmosphere environment sun direction should resolve elevation");
    require(std::abs(sun.z) < 0.0001F,
            "atmosphere environment sun direction should face the requested azimuth");

    const cubey::render::ViewRayBasis3D view_rays{
        .right_aspect = {1.0F, 0.0F, 0.0F, 1.5F},
        .up_tan_half_fovy = {0.0F, 1.0F, 0.0F, 0.75F},
        .forward = {0.0F, 0.0F, -1.0F, 0.0F},
    };
    const cubey::render::AtmosphereEnvironmentFrameUniforms uniforms =
        cubey::render::atmosphere_environment_frame_uniforms(
            config, {
                        .view_rays = view_rays,
                        .render_view = cubey::render::AtmosphereEnvironmentRenderView::Moon,
                    });

    require(uniforms.camera_right_aspect == view_rays.right_aspect,
            "atmosphere environment should preserve packed view ray right/aspect");
    require(uniforms.camera_up_tan_half_fovy == view_rays.up_tan_half_fovy,
            "atmosphere environment should preserve packed view ray up/fovy");
    require_near(uniforms.camera_forward_debug_view.z, -1.0F, 0.0001F,
                 "atmosphere environment should preserve packed forward ray");
    require(uniforms.camera_forward_debug_view.w ==
                static_cast<float>(static_cast<std::uint32_t>(
                    cubey::render::AtmosphereEnvironmentRenderView::Moon)),
            "atmosphere environment should pack the debug render view");
    require_near(uniforms.camera_position_radius.y, config.bottom_radius_km + 2.0F, 0.0001F,
                 "atmosphere environment should synthesize camera radius from altitude");
    require_near(uniforms.camera_position_radius.w, config.bottom_radius_km, 0.0001F,
                 "atmosphere environment should pack planet radius with camera position");
    require(uniforms.moon_options.x == 0.0F,
            "atmosphere environment should pack the moon enable flag");
    require(uniforms.celestial_render_options.x == 1.0F,
            "atmosphere environment should pack the sun disk draw flag");
    require(uniforms.celestial_render_options.y == 1.0F,
            "atmosphere environment should pack the night sky draw flag");
    require(uniforms.milky_way_options.w == 1.0F,
            "atmosphere environment should pack camera visual mode for Milky Way rendering");
    require(uniforms.celestial_options.z ==
                std::sin(cubey::render::atmosphere_environment_degrees_to_radians(
                    config.time_of_day.latitude_degrees)),
            "atmosphere environment should pack the observer latitude sine");
    require(uniforms.render_options.x == 0.0F,
            "atmosphere environment should default to ground rendering");
    require_near(uniforms.rayleigh.x, config.rayleigh_scattering.x * 1.25F, 0.0001F,
                 "atmosphere environment should pack scaled Rayleigh scattering");
    require_near(uniforms.mie.x, config.mie_scattering * 0.75F, 0.0001F,
                 "atmosphere environment should pack scaled Mie scattering");
    require_near(uniforms.ozone.y, config.ozone_absorption.y * 1.50F, 0.0001F,
                 "atmosphere environment should pack scaled ozone absorption");

    config.ground_mode = cubey::render::AtmosphereEnvironmentGroundMode::SkyOnly;
    const cubey::render::AtmosphereEnvironmentFrameUniforms sky_only_uniforms =
        cubey::render::atmosphere_environment_frame_uniforms(
            config, {
                        .view_rays = view_rays,
                        .render_view = cubey::render::AtmosphereEnvironmentRenderView::Final,
                    });
    require(sky_only_uniforms.render_options.x == 1.0F,
            "atmosphere environment should pack sky-only ground policy");

    config.ground_mode = cubey::render::AtmosphereEnvironmentGroundMode::SkyOnlyNoGroundOcclusion;
    const cubey::render::AtmosphereEnvironmentFrameUniforms no_ground_uniforms =
        cubey::render::atmosphere_environment_frame_uniforms(
            config, {
                        .view_rays = view_rays,
                        .render_view = cubey::render::AtmosphereEnvironmentRenderView::Final,
                    });
    require(no_ground_uniforms.render_options.x == 2.0F,
            "atmosphere environment should pack no-ground-occlusion sky policy");
    require(no_ground_uniforms.render_options.z == 0.0F,
            "the standard sky should keep its horizon by default");
    const auto soft_sky = cubey::render::atmosphere_environment_frame_uniforms(
        config, {.view_rays = view_rays, .sky_horizon_softness = 0.12F});
    require(soft_sky.render_options.z == 0.12F &&
                soft_sky.sun_direction_radius == no_ground_uniforms.sun_direction_radius,
            "sky softness should affect only the backdrop sample direction");
    const auto diagnostic = cubey::render::atmosphere_environment_frame_uniforms(
        config, {.view_rays = view_rays,
                 .render_view = cubey::render::AtmosphereEnvironmentRenderView::Transmittance,
                 .sky_horizon_softness = 0.12F});
    require(diagnostic.render_options.z == 0.0F, "diagnostics should sample the unmodified sky");

    const cubey::render::AtmosphereEnvironmentFrameUniforms explicit_camera_uniforms =
        cubey::render::atmosphere_environment_frame_uniforms(
            config, {
                        .view_rays = view_rays,
                        .render_view = cubey::render::AtmosphereEnvironmentRenderView::Final,
                        .camera_position_km = {3.0F, 4.0F, 5.0F},
                        .camera_position_km_explicit = true,
                    });
    require_near(explicit_camera_uniforms.camera_position_radius.x, 3.0F, 0.0001F,
                 "atmosphere environment should preserve explicit camera position x");
    require_near(explicit_camera_uniforms.camera_position_radius.y, 4.0F, 0.0001F,
                 "atmosphere environment should preserve explicit camera position y");
    require_near(explicit_camera_uniforms.camera_position_radius.z, 5.0F, 0.0001F,
                 "atmosphere environment should preserve explicit camera position z");
}

void test_atmosphere_environment_packs_celestial_frame_uniforms() {
    cubey::render::AtmosphereEnvironmentConfig config;
    config.sun_elevation_degrees = -30.0F;
    config.sun_azimuth_degrees = 0.0F;
    config.moon.angular_radius_scale = 2.0F;

    cubey::render::CelestialSystem celestial;
    celestial.sun.direction = {0.0F, 1.0F, 0.0F};
    celestial.sun.angular_radius_rad = 0.010F;
    celestial.moon.direction = {0.0F, 0.0F, 1.0F};
    celestial.moon.phase_fraction = 0.5F;
    celestial.moon.angular_radius_rad = 0.020F;
    celestial.planet_rotation_angle_rad = std::numbers::pi_v<float> * 0.5F;

    const cubey::render::AtmosphereEnvironmentFrameUniforms uniforms =
        cubey::render::atmosphere_environment_frame_uniforms_from_celestial(
            config, celestial,
            {
                .view_rays =
                    cubey::render::ViewRayBasis3D{
                        .right_aspect = {1.0F, 0.0F, 0.0F, 1.5F},
                        .up_tan_half_fovy = {0.0F, 1.0F, 0.0F, 0.75F},
                        .forward = {0.0F, 0.0F, -1.0F, 0.0F},
                    },
                .render_view = cubey::render::AtmosphereEnvironmentRenderView::Final,
            });

    require_near(uniforms.sun_direction_radius.y, 1.0F, 0.0001F,
                 "celestial atmosphere bridge should override sun direction");
    require_near(uniforms.sun_direction_radius.w, 0.010F, 0.0001F,
                 "celestial atmosphere bridge should override sun radius");
    require_near(uniforms.moon_direction_radius.z, 1.0F, 0.0001F,
                 "celestial atmosphere bridge should override moon direction");
    require_near(uniforms.moon_direction_radius.w, 0.040F, 0.0001F,
                 "celestial atmosphere bridge should preserve moon radius scale");
    require_near(uniforms.moon_options.w, 1.0F, 0.0001F,
                 "celestial atmosphere bridge should derive full-moon illumination");
    require(std::abs(uniforms.celestial_options.x) < 0.0001F,
            "celestial atmosphere bridge should pack shared sidereal rotation cosine");
    require_near(uniforms.celestial_options.y, 1.0F, 0.0001F,
                 "celestial atmosphere bridge should pack shared sidereal rotation sine");
}

void test_atmosphere_environment_resolves_celestial_time_math() {
    require_near(
        cubey::render::atmosphere_environment_radians_to_degrees(std::numbers::pi_v<float>), 180.0F,
        0.0001F, "atmosphere environment should convert radians to degrees");
    require_near(cubey::render::atmosphere_environment_wrap_time_hours(25.5F), 1.5F, 0.0001F,
                 "atmosphere environment should wrap time after midnight");
    require_near(cubey::render::atmosphere_environment_wrap_time_hours(-1.0F), 23.0F, 0.0001F,
                 "atmosphere environment should wrap negative time before midnight");
    require_near(cubey::render::atmosphere_environment_wrap_signed_degrees(190.0F), -170.0F,
                 0.0001F, "atmosphere environment should wrap azimuth into signed degrees");
    require_near(cubey::render::atmosphere_environment_advance_day_of_year(365.0F, 2), 1.0F,
                 0.0001F, "atmosphere environment should wrap positive day-of-year advancement");
    require_near(cubey::render::atmosphere_environment_wrap_unit(-0.25F), 0.75F, 0.0001F,
                 "atmosphere environment should wrap unit intervals");

    cubey::render::AtmosphereEnvironmentTimeOfDay solar_noon;
    solar_noon.time_hours = 12.0F;
    solar_noon.day_of_year = 80.0F;
    solar_noon.latitude_degrees = 30.0F;
    solar_noon.azimuth_offset_degrees = 0.0F;
    const cubey::render::AtmosphereEnvironmentSolarPosition position =
        cubey::render::atmosphere_environment_solar_position(solar_noon);
    require_near(position.elevation_degrees, 60.0F, 0.2F,
                 "atmosphere environment should resolve equinox noon solar elevation");
    require_near(position.azimuth_degrees, 0.0F, 0.2F,
                 "atmosphere environment should resolve equinox noon solar azimuth");

    const cubey::math::Vec3 east =
        cubey::render::atmosphere_environment_direction_from_alt_az(0.0F, 90.0F);
    require_near(east.x, 1.0F, 0.0001F,
                 "atmosphere environment should convert azimuth to direction X");
    require(std::abs(east.y) < 0.0001F && std::abs(east.z) < 0.0001F,
            "atmosphere environment should keep horizon east direction level");

    const cubey::render::AtmosphereEnvironmentMoon full_moon{
        .enabled = true,
        .disk_intensity = 1.0F,
        .moonlight_intensity = 1.0F,
        .phase_offset_days = 14.765294F,
        .angular_radius_scale = 2.0F,
    };
    cubey::render::AtmosphereEnvironmentTimeOfDay lunar_time = solar_noon;
    lunar_time.time_hours = 0.0F;
    const cubey::render::AtmosphereEnvironmentLunarState lunar =
        cubey::render::atmosphere_environment_lunar_state(lunar_time, full_moon);
    require_near(lunar.phase_fraction, 0.5F, 0.001F,
                 "atmosphere environment should resolve full moon phase fraction");
    require_near(lunar.illumination, 1.0F, 0.001F,
                 "atmosphere environment should resolve full moon illumination");
    require_near(lunar.angular_radius, 0.00452F * 2.0F, 0.000001F,
                 "atmosphere environment should scale lunar angular radius");

    require(cubey::render::atmosphere_environment_auto_exposure(2.0F, 0.0F) >
                cubey::render::atmosphere_environment_auto_exposure(60.0F, 0.0F),
            "atmosphere environment auto exposure should brighten low sun");
    require(cubey::render::atmosphere_environment_auto_exposure(-20.0F, 4.0F) <= 4.0F,
            "atmosphere environment auto exposure should stay clamped");
}

void test_atmosphere_environment_lighting_projects_diffuse_sh() {
    cubey::render::AtmosphereEnvironmentConfig day_config;
    day_config.sun_elevation_degrees = 55.0F;
    day_config.sun_azimuth_degrees = 20.0F;
    const cubey::render::AtmosphereEnvironmentLighting day_lighting =
        cubey::render::atmosphere_environment_lighting(day_config);

    cubey::render::AtmosphereEnvironmentConfig night = day_config;
    night.sun_elevation_degrees = -24.0F;
    const cubey::render::AtmosphereEnvironmentLighting night_lighting =
        cubey::render::atmosphere_environment_lighting(night);

    require(day_lighting.diffuse_irradiance_sh.size() == 9U,
            "atmosphere lighting should project L2 SH coefficients");
    for (const cubey::math::Vec3& coefficient : day_lighting.diffuse_irradiance_sh) {
        require(std::isfinite(coefficient.x) && std::isfinite(coefficient.y) &&
                    std::isfinite(coefficient.z),
                "atmosphere lighting SH coefficients should be finite");
    }

    const cubey::math::Vec3 day_up = cubey::render::atmosphere_environment_evaluate_sh(
        day_lighting.diffuse_irradiance_sh, {0.0F, 1.0F, 0.0F});
    const cubey::math::Vec3 day_down = cubey::render::atmosphere_environment_evaluate_sh(
        day_lighting.diffuse_irradiance_sh, {0.0F, -1.0F, 0.0F});
    const cubey::math::Vec3 night_up = cubey::render::atmosphere_environment_evaluate_sh(
        night_lighting.diffuse_irradiance_sh, {0.0F, 1.0F, 0.0F});

    require(day_lighting.sun_intensity > night_lighting.sun_intensity,
            "daylight atmosphere lighting should produce stronger sun intensity than night");
    require(day_up.y > night_up.y * 8.0F,
            "daylight atmosphere SH should be much brighter than night SH");
    require(day_up.y > day_down.y,
            "daylight atmosphere SH should light upward-facing normals more than ground-facing");
    require(day_up.x < 1.0F && day_up.y < 1.0F && day_up.z < 1.0F,
            "daylight diffuse SH should use a pi-normalized Lambert response");
    require(day_lighting.primary_light_intensity == day_lighting.sun_intensity,
            "daylight primary atmosphere light should be the sun");
    require(day_lighting.ambient_color.y == day_up.y,
            "atmosphere ambient fallback should come from upward diffuse SH");
}

void test_atmosphere_background_pass_declares_frame_and_atlas_bindings() {
    const cubey::render::MaterialPassInfo pass = cubey::render::atmosphere_background_pass_info();
    require(pass.label == "atmosphere.fullscreen",
            "atmosphere background pass should keep the fullscreen label");
    require(pass.descriptor_sets.size() == 1U,
            "atmosphere background pass should use one descriptor set");
    require(pass.descriptor_sets[0].set == 0U,
            "atmosphere background pass should use descriptor set zero");
    require(pass.descriptor_sets[0].bindings.size() == 2U,
            "atmosphere background pass should bind frame uniforms and night sky");
    require(
        pass.descriptor_sets[0].bindings[0].binding ==
            static_cast<std::uint32_t>(cubey::render::AtmosphereBackgroundBinding::FrameUniforms),
        "atmosphere background frame uniforms should use binding zero");
    require(pass.descriptor_sets[0].bindings[0].type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            "atmosphere background frame uniforms should use a uniform buffer");
    require(pass.descriptor_sets[0].bindings[1].binding ==
                static_cast<std::uint32_t>(cubey::render::AtmosphereBackgroundBinding::NightSkyAtlas),
            "atmosphere background night sky atlas should use binding one");
    require(pass.descriptor_sets[0].bindings[1].type == VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            "atmosphere background night sky atlas should be sampled");
    require(pass.push_constants.empty(),
            "atmosphere background pass should not use push constants");
}

void test_atmosphere_background_texture_bindings_reject_null_atlases() {
    bool threw = false;
    try {
        cubey::render::validate_atmosphere_background_texture_bindings({});
    } catch (const std::runtime_error&) {
        threw = true;
    }

    require(threw, "atmosphere background bindings should reject missing atlas handles");
}

void test_atmosphere_reflection_probe_declares_prefilter_pass() {
    const cubey::render::MaterialPassInfo prefilter =
        cubey::render::atmosphere_reflection_prefilter_pass_info();
    require(prefilter.label == "atmosphere.reflection.prefilter",
            "atmosphere reflection prefilter pass should keep its label");
    require(prefilter.descriptor_sets.size() == 1U,
            "atmosphere reflection prefilter pass should declare one descriptor set");
    require(prefilter.descriptor_sets[0].bindings.size() == 2U,
            "atmosphere reflection prefilter pass should bind uniforms and sky radiance");
}

void test_atmosphere_reflection_probe_uses_per_subresource_uniform_materials() {
    const std::filesystem::path source_root{CUBEY_SOURCE_DIR};
    const std::string header = cubey::tests::read_source_file(
        source_root / "include/cubey/render/atmosphere_reflection_probe.h");
    const std::string source = cubey::tests::read_source_file(
        source_root / "src/cubey/render/atmosphere_reflection_probe.cpp");

    cubey::tests::require_contains(
        header, "sky_face_materials_",
        "reflection probe should keep distinct atmosphere uniforms per sky face");
    cubey::tests::require_contains(
        header, "prefilter_materials_",
        "reflection probe should keep distinct prefilter uniforms per face mip");
    cubey::tests::require_contains(
        source, "sky_face_material(face_index)",
        "reflection probe should upload sky face uniforms to a face-local material");
    cubey::tests::require_contains(
        source, "prefilter_material(mip_level, face_index)",
        "reflection probe should upload prefilter uniforms to a subresource-local material");
}
