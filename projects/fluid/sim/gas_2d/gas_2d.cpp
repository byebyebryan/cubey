#include "gas_2d.h"

#include <cubey/host/imgui_helpers.h>
#include <cubey/vulkan/memory_barriers.h>

#include <imgui.h>

#include <cstdio>
#include <stdexcept>

namespace cubey::projects::fluid::gas {
namespace {

// Matches stepInfo.w in gas_2d.glsl. The presentation and the velocity
// diagnostics must both use the profile selected at the start of the run.
enum Profile : std::uint32_t {
    BurnerFlame,
    PulseComparison,
    RollingCap
};

enum Kernel : std::size_t {
    Predict,
    React,
    Force,
    Transform,
    Project,
    Glow
};
constexpr std::array shaders{
    "gas_2d_predict.comp.spv", "gas_2d_react.comp.spv",   "gas_2d_force.comp.spv",
    "gas_2d_dst.comp.spv",     "gas_2d_project.comp.spv", "gas_2d_glow.comp.spv",
};

class Gas2D final : public Scene {
  public:
    explicit Gas2D(Burner kind, const std::filesystem::path& shader_dir)
        : Scene(
              kind == Burner::Flame ? "fire_2d" : "explosion_2d",
              kind == Burner::Flame ? "Fire 2D | Last flame" : "Explosion 2D | Rolling cap",
              kind == Burner::Flame
                  ? std::vector<std::string>{"beauty", "fuel", "heat", "burn", "velocity"}
                  : std::vector<std::string>{"beauty", "heat", "velocity", "target", "divergence"},
              kind == Burner::Flame ? 272U : 158U, shader_dir, "gas_2d.frag.spv"),
          flame_(kind == Burner::Flame) {}

    void options(config::Schema::Builder& builder) override {
        using config::ValueType;
        builder.bind(option("grid_height", "Grid", "Pressure intervals along the short axis.",
                            ValueType::Enum, {}, {"256", "512"}),
                     height_option_);
        if (flame_) {
            builder.bind(option("feed", "Feed", "Enable the fuel supply.", ValueType::Bool), feed_)
                .bind(option("ignite", "Ignite", "Warm the burner once at start.", ValueType::Bool),
                      ignite_)
                .bind(option("cutoff", "Cutoff", "Last tick with fuel, zero keeps feeding.",
                             ValueType::UInt32),
                      cutoff_)
                .bind(option("draft", "Draft", "Strength of the passing crossdraft.",
                             ValueType::Float,
                             {.has_min = true, .has_max = true, .min = 0, .max = 2}),
                      draft_);
        } else {
            builder
                .bind(option("comparison", "Comparison",
                             "Isolate lift and a 20-tick pulse without the rolling cap's gusts.",
                             ValueType::Bool),
                      comparison_requested_)
                .bind(option("expansion", "Expansion", "Request net outflow in the warm patch.",
                             ValueType::Bool),
                      expand_);
        }
    }

    void controls(const input::FilteredInputFrame& input) override {
        if (input.key_pressed(input::Key::V)) {
            if (flame_)
                feed_ = !feed_;
            else
                expand_ = !expand_;
        }
    }

    void panel(std::uint32_t tick) override {
        if (flame_) {
            host::imgui_checkbox("Fuel (V)", &feed_, "Only the first tick supplies ignition heat.");
            host::imgui_checkbox("Ignite on reset", &ignite_);
            host::imgui_slider_float("Crossdraft", &draft_, 0.0F, 2.0F);
            host::imgui_slider_uint32("Last feed", &cutoff_, 0U, 300U,
                                      "Set to zero for continuous fuel.");
            if (!feed_)
                ImGui::TextUnformatted("Fuel off. V enables the supply.");
            else if (cutoff_ != 0 && tick >= cutoff_)
                ImGui::TextUnformatted("Cutoff reached. R restarts the burner.");
            else if (cutoff_ == 0)
                ImGui::TextUnformatted("Continuous fuel supply.");
            else
                ImGui::Text("Feeding through tick %u.", cutoff_);
        } else {
            host::imgui_checkbox("Comparison", &comparison_requested_,
                                 "On reset, isolate lift and a 20-tick pulse.");
            host::imgui_checkbox("Expansion (V)", &expand_,
                                 "Reset to compare the same warm patch.");
            if (comparison_ != comparison_requested_)
                ImGui::TextUnformatted("Press R to start the selected scene.");
            else if (!comparison_)
                ImGui::TextUnformatted(expand_ ? "Rolling cap. The pulse tapers away."
                                               : "No expansion. Lift and gusts remain.");
            else if (!expand_)
                ImGui::TextUnformatted("Lift only. Reset to compare.");
            else if (tick > 20)
                ImGui::TextUnformatted("Pulse ended. The wake keeps moving.");
            else
                ImGui::TextUnformatted("Pulse on ticks 1-20. Reset to compare.");
        }
        ImGui::Text("Open grid  %u x %u", width_ - 1U, height_ - 1U);
    }

    void create(vulkan::Device& device, ProjectGpuServices& gpu) override {
        height_ = height_option_ == "512" ? 512U : 256U;
        width_ = 2U * height_;
        const auto& limits = device.properties().limits;
        if (limits.maxComputeSharedMemorySize < 2048U * 2U * sizeof(float) ||
            limits.maxComputeWorkGroupInvocations < 128U ||
            limits.maxComputeWorkGroupSize[0] < 128U)
            throw std::runtime_error("the 2D pressure transform needs 16 KiB and 128 lanes");
        std::printf("gas 2D: %ux%u interior, %ux%u stored, open pressure boundaries\n", width_ - 1U,
                    height_ - 1U, width_ + 1U, height_ + 1U);
        const std::size_t cells = (width_ + 1U) * (height_ + 1U);
        const std::vector<float> zero(cells * 8U, 0.0F);
        std::array<vulkan::DescriptorSetBindingConfig, 4> entries{};
        for (std::uint32_t i = 0; i < entries.size(); ++i) {
            const auto size = cells * (i == 3U ? 1U : 8U) * sizeof(float);
            fields_.emplace_back(gpu.upload_device_buffer(zero.data(), size,
                                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
                                                              VK_BUFFER_USAGE_TRANSFER_SRC_BIT |
                                                              VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                                                          "gas 2D state"));
            entries[i] = {.binding = i,
                          .type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                          .stage_flags =
                              VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_FRAGMENT_BIT};
        }
        bindings_.emplace(device, vulkan::DescriptorSetInfo(entries));
        vulkan::DescriptorWriteBatch writes;
        for (std::uint32_t i = 0; i < fields_.size(); ++i)
            writes.storage_buffer(bindings_->set(), i, fields_[i].handle(), fields_[i].size());
        writes.update(device);
        pipelines(device, shaders);
    }

    void reset(VkCommandBuffer cmd) override {
        comparison_ = comparison_requested_;
        for (const auto& field : fields_)
            vkCmdFillBuffer(cmd, field.handle(), 0, field.size(), 0);
        vulkan::record_transfer_write_barrier(
            cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
            VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT);
    }

    Constants constants(std::uint32_t tick) const override {
        const bool feeding = feed_ && (cutoff_ == 0U || tick <= cutoff_);
        const auto profile = flame_ ? BurnerFlame : (comparison_ ? PulseComparison : RollingCap);
        const bool expanding =
            expand_ && (profile == RollingCap || (profile == PulseComparison && tick <= 20U));
        return {.grid = {width_, height_},
                .step = {tick, view, 0, profile},
                .options = {feeding ? 1.0F : 0.0F, ignite_ ? 1.0F : 0.0F, draft_,
                            expanding ? 1.0F : 0.0F}};
    }

    void step(VkCommandBuffer cmd, std::uint32_t tick) override {
        auto pc = constants(tick);
        const render::ComputeDispatchGroups grid{width_ / 8U + 1U, height_ / 8U + 1U};
        dispatch(cmd, Predict, grid, pc);
        dispatch(cmd, React, grid, pc);
        // Odd extension diagonalizes the five-point Laplacian. Transform
        // X, Y, divide by its eigenvalues, then invert Y and X. After a large
        // pulse the small pressure gradients can lose precision in float.
        // Project that residual once more with the original target.
        const auto solves = flame_ ? 1U : 2U;
        for (std::uint32_t solve = 0; solve < solves; ++solve) {
            pc.step[2] = solve;
            dispatch(cmd, Force, grid, pc);
            for (std::uint32_t pass = 0; pass < 4; ++pass) {
                pc.step[2] = pass;
                dispatch(cmd, Transform, {(pass == 0U || pass == 3U ? height_ : width_) - 1U}, pc);
            }
            pc.step[2] = solve;
            dispatch(cmd, Project, grid, pc);
        }
        pc.step[2] = 0;
        dispatch(cmd, Glow, grid, pc);
        pc.step[2] = 1;
        dispatch(cmd, Glow, grid, pc);
    }

    void inspect(ProjectGpuServices& gpu, const std::filesystem::path& folder,
                 std::uint32_t tick) override {
        const auto& state = fields_.front();
        save_bytes(folder / ("grid-" + std::to_string(tick) + ".f32"),
                   gpu.readback_buffer(state.handle(), state.size(), "gas 2D fields"));
    }

  private:
    const bool flame_;
    std::string height_option_ = "256";
    std::uint32_t height_ = 256, width_ = 512;
    bool feed_ = true, ignite_ = true, expand_ = true;
    bool comparison_requested_ = false, comparison_ = false;
    std::uint32_t cutoff_ = 200;
    float draft_ = 1.25F;
    std::vector<vulkan::Buffer> fields_;
};
} // namespace

std::unique_ptr<Scene> make_gas_2d(Burner kind, const std::filesystem::path& shaders_dir) {
    return std::make_unique<Gas2D>(kind, shaders_dir);
}
} // namespace cubey::projects::fluid::gas
