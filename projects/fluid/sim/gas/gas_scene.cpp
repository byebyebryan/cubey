#include "gas_scene.h"

#include <cubey/vulkan/command_recorder.h>
#include <cubey/vulkan/memory_barriers.h>

#include <algorithm>
#include <fstream>
#include <utility>

namespace cubey::projects::fluid::gas {

config::OptionSpec option(std::string key, std::string label, std::string help,
                          config::ValueType type, config::Range range,
                          std::vector<std::string> choices) {
    std::string cli = key;
    std::replace(cli.begin(), cli.end(), '_', '-');
    return {.path = "gas." + key,
            .cli_name = "--" + cli,
            .negative_cli_name = type == config::ValueType::Bool ? "--no-" + cli : "",
            .label = std::move(label),
            .group_path = "Gas simulation",
            .help = std::move(help),
            .type = type,
            .range = range,
            .enum_values = std::move(choices)};
}

void save_bytes(const std::filesystem::path& path, std::span<const std::uint8_t> bytes) {
    std::ofstream stream;
    stream.exceptions(std::ios::failbit | std::ios::badbit);
    stream.open(path, std::ios::binary);
    stream.write(reinterpret_cast<const char*>(bytes.data()),
                 static_cast<std::streamsize>(bytes.size()));
    stream.close();
}

Scene::Scene(std::string id, std::string label, std::vector<std::string> modes, std::uint32_t ticks,
             std::filesystem::path shaders, std::string fragment)
    : name(std::move(id)), title(std::move(label)), views(std::move(modes)), duration(ticks),
      shaders_(std::move(shaders)), fragment_(std::move(fragment)) {}

void Scene::pipelines(vulkan::Device& device, std::span<const char* const> kernels) {
    const std::array ranges{VkPushConstantRange{VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(Constants)}};
    kernels_.resize(kernels.size());
    for (std::size_t i = 0; i < kernels.size(); ++i) {
        render::emplace_single_set_compute_pipeline_resource(
            kernels_[i], device, render::compute_shader_file(shaders_ / kernels[i]),
            bindings_->layout(), ranges);
    }
}

void Scene::resize(vulkan::Device& device, VkFormat format, VkExtent2D extent) {
    const std::array stages{render::vertex_shader_file(shaders_ / "gas.vert.spv"),
                            render::fragment_shader_file(shaders_ / fragment_)};
    const std::array layouts{bindings_->layout()};
    const render::MaterialPassInfo pass{
        .label = "gas.render",
        .push_constants = {{VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(Constants)}},
    };
    graphics_.emplace(device, render::GraphicsPipelineFileResourceConfig{
                                  .extent = extent,
                                  .color_format = format,
                                  .shader_stage_files = stages,
                                  .descriptor_set_layouts = layouts,
                                  .material_pass = pass,
                              });
}

void Scene::dispatch(VkCommandBuffer cmd, std::size_t kernel, render::ComputeDispatchGroups groups,
                     const Constants& parameters) const {
    render::record_compute_pipeline_dispatch(
        vulkan::CommandRecorder(cmd),
        render::compute_pipeline_dispatch_info(*kernels_.at(kernel), bindings_->set(), groups),
        VK_SHADER_STAGE_COMPUTE_BIT, parameters);
    vulkan::record_compute_shader_write_barrier(cmd);
}

void Scene::draw(VkCommandBuffer cmd, render::ColorTargetView target, std::uint32_t tick) {
    prepare_draw(cmd, tick);
    auto push = constants(tick);
    push.output = {static_cast<float>(target.extent.width),
                   static_cast<float>(target.extent.height)};
    render::record_render_target_pass(
        vulkan::CommandRecorder(cmd), render::render_target_view(target),
        render::RenderClearValues{.color = render::color_clear_value(0.0F, 0.0F, 0.0F, 1.0F)},
        [&](const vulkan::CommandRecorder& pass) {
            render::record_fullscreen_pipeline_draw(
                pass, {.pipeline = &graphics_.value(), .descriptor_set = bindings_->set()},
                VK_SHADER_STAGE_FRAGMENT_BIT, push);
        });
}
} // namespace cubey::projects::fluid::gas
