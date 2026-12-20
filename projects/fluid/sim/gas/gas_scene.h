#pragma once

#include <cubey/core/config_schema.h>
#include <cubey/engine/project_gpu_services.h>
#include <cubey/host/common_config.h>
#include <cubey/input/input.h>
#include <cubey/render/pass.h>
#include <cubey/render/pipeline_resource.h>
#include <cubey/vulkan/descriptors.h>

#include <array>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace cubey::projects::fluid::gas {

// Frame zero is the reset state. Each subsequent simulation tick is independent
// of video frame rate, window delta, camera, diagnostic view and readback.
struct Playback {
    host::CommonRunConfig common{};
    std::uint32_t pre_roll = 0;
    bool freeze = false;
    std::string view = "beauty";
    std::filesystem::path dump_dir;
    std::uint32_t dump_first = 1;
    std::uint32_t dump_last = 1;
};

struct Constants {
    std::array<std::uint32_t, 4> grid{};
    std::array<std::uint32_t, 4> step{};
    std::array<float, 4> options{};
    std::array<float, 4> camera{};
    std::array<float, 4> output{};
};
static_assert(sizeof(Constants) == 80);

config::OptionSpec option(std::string key, std::string label, std::string help,
                          config::ValueType type, config::Range range = {},
                          std::vector<std::string> choices = {});
void save_bytes(const std::filesystem::path& path, std::span<const std::uint8_t> bytes);

class Scene {
  public:
    Scene(std::string name, std::string title, std::vector<std::string> views,
          std::uint32_t duration, std::filesystem::path shaders, std::string fragment);
    virtual ~Scene() = default;
    Scene(const Scene&) = delete;
    Scene& operator=(const Scene&) = delete;

    const std::string name;
    const std::string title;
    const std::vector<std::string> views;
    const std::uint32_t duration;
    std::uint32_t view = 0;

    virtual void options(config::Schema::Builder& builder) = 0;
    virtual void controls(const input::FilteredInputFrame& input) = 0;
    virtual void panel(std::uint32_t tick) = 0;
    virtual void create(vulkan::Device& device, ProjectGpuServices& gpu) = 0;
    virtual void reset(VkCommandBuffer cmd) = 0;
    virtual void step(VkCommandBuffer cmd, std::uint32_t tick) = 0;
    virtual void inspect(ProjectGpuServices& gpu, const std::filesystem::path& folder,
                         std::uint32_t tick) = 0;
    virtual void pose(float /*progress*/) {}

    void resize(vulkan::Device& device, VkFormat format, VkExtent2D extent);
    void drop_target() {
        graphics_.reset();
    }
    void draw(VkCommandBuffer cmd, render::ColorTargetView target, std::uint32_t tick);

  protected:
    virtual void prepare_draw(VkCommandBuffer /*cmd*/, std::uint32_t /*tick*/) {}
    virtual Constants constants(std::uint32_t tick) const = 0;
    void pipelines(vulkan::Device& device, std::span<const char* const> kernels);
    void dispatch(VkCommandBuffer cmd, std::size_t kernel, render::ComputeDispatchGroups groups,
                  const Constants& parameters) const;

    std::optional<vulkan::DescriptorSetBundle> bindings_;

  private:
    const std::filesystem::path shaders_;
    const std::string fragment_;
    std::optional<render::GraphicsPipelineResource> graphics_;
    std::deque<std::optional<render::ComputePipelineResource>> kernels_;
};

int run(int argc, char** argv, std::unique_ptr<Scene> scene);
} // namespace cubey::projects::fluid::gas
