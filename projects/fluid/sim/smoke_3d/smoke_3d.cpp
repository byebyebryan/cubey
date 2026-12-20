#include "smoke_3d.h"

#include "../common/dense_volume.h"

#include <cubey/host/imgui_helpers.h>
#include <cubey/render/texture.h>
#include <cubey/vulkan/image_transitions.h>
#include <cubey/vulkan/immediate_commands.h>
#include <cubey/vulkan/memory_barriers.h>

#include <imgui.h>

#include <algorithm>
#include <cstdio>
#include <stdexcept>

namespace cubey::projects::fluid::gas {
namespace {

enum Volume : std::uint32_t {
    Velocity,
    Dye,
    VelocityPrediction,
    DyePrediction,
    VelocityCorrection,
    DyeCorrection,
    Curl,
    Imbalance,
    PressureA,
    PressureB,
    Light,
    Count
};
enum Kernel : std::size_t {
    Predict,
    Correct,
    MeasureCurl,
    Feed,
    Divergence,
    Pressure,
    Project,
    Illuminate
};
constexpr std::array kernels{
    "predict.comp.spv",    "correct.comp.spv",  "curl.comp.spv",    "feeds.comp.spv",
    "divergence.comp.spv", "pressure.comp.spv", "project.comp.spv", "light.comp.spv",
};
constexpr VkFormat scalar = VK_FORMAT_R16_SFLOAT;
constexpr VkFormat pair = VK_FORMAT_R16G16_SFLOAT;
constexpr VkFormat vector = VK_FORMAT_R16G16B16A16_SFLOAT;
constexpr std::array<VkFormat, Count> formats{
    vector, pair, vector, pair, vector, pair, vector, scalar, scalar, scalar, pair,
};

void check_device(const vulkan::Device& device) {
    const auto& limits = device.properties().limits;
    if (!device.supports_shader_storage_image_extended_formats() ||
        limits.maxPerStageDescriptorStorageImages < Count ||
        limits.maxPerStageDescriptorSamplers < Count ||
        limits.maxPerStageDescriptorSampledImages < Count) {
        throw std::runtime_error(
            "Smoke 3D requires extended storage formats and 11 sampled volumes");
    }
    for (const auto format : {scalar, pair, vector}) {
        VkFormatProperties properties{};
        vkGetPhysicalDeviceFormatProperties(device.physical_device(), format, &properties);
        const auto needed = VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT |
                            VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT |
                            VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT;
        if ((properties.optimalTilingFeatures & needed) != needed)
            throw std::runtime_error(
                "Smoke 3D needs filtered R, RG and RGBA half-float storage images");
    }
}

class SmokeVolume final : public Scene {
  public:
    explicit SmokeVolume(const std::filesystem::path& shader_dir)
        : Scene("smoke_3d", "Smoke 3D | Bowed Plumes",
                {"beauty", "amber", "cyan", "dye-slice", "velocity-slice", "layer"}, 202U,
                shader_dir, "smoke_3d.frag.spv") {}

    void options(config::Schema::Builder& builder) override {
        using config::ValueType;
        const auto range = [](double low, double high) {
            return config::Range{.has_min = true, .has_max = true, .min = low, .max = high};
        };
        builder
            .bind(option("grid_width", "Width", "Long axis of the dense volume.", ValueType::Enum,
                         {}, {"144", "192", "240", "288", "336", "384"}),
                  width_)
            .bind(option("depth_offset", "Depth offset", "Opposite displacements of the nozzles.",
                         ValueType::Float, range(-0.09, 0.09)),
                  offset_)
            .bind(option("twist", "Twist", "Strength of the dye-free kick at contact.",
                         ValueType::Float, range(0, 3)),
                  twist_)
            .bind(option("yaw", "Yaw", "Camera heading in degrees.", ValueType::Float,
                         range(-360, 360)),
                  yaw_)
            .bind(option("pitch", "Pitch", "Camera elevation in degrees.", ValueType::Float,
                         range(-85, 85)),
                  pitch_)
            .bind(option("zoom", "Zoom", "Magnification of the default framing.", ValueType::Float,
                         range(0.5, 2)),
                  zoom_)
            .bind(option("orbit", "Orbit", "Degrees to turn during a movie.", ValueType::Float,
                         range(-360, 360)),
                  orbit_)
            .bind(option("slice", "Slice", "Z plane of the two section views.", ValueType::Float,
                         range(0, 1)),
                  slice_)
            .bind(option("layer_depth", "Layer", "Camera-facing plane in cells toward the eye.",
                         ValueType::Float, range(-200, 200)),
                  depth_)
            .bind(option("sweep", "Depth scan", "Shift the layer by this many cells over a movie.",
                         ValueType::Float, range(-400, 400)),
                  sweep_);
    }

    void controls(const input::FilteredInputFrame& input) override {
        const auto delta = input.mouse_button_delta(input::MouseButton::Left);
        yaw_ -= static_cast<float>(delta.x) * 0.32F;
        pitch_ = std::clamp(pitch_ + static_cast<float>(delta.y) * 0.28F, -85.0F, 85.0F);
        zoom_ = std::clamp(zoom_ + static_cast<float>(input.scroll_delta().y) * 0.055F, 0.5F, 2.0F);
        if (input.key_pressed(input::Key::V))
            yaw_ += 90.0F;
        if (yaw_ > 180.0F)
            yaw_ -= 360.0F;
        if (yaw_ < -180.0F)
            yaw_ += 360.0F;
    }

    void panel(std::uint32_t /*tick*/) override {
        ImGui::TextUnformatted("Drag to orbit. V turns by 90 degrees.");
        if (host::imgui_button("Front")) {
            yaw_ = 10.0F;
            pitch_ = 6.0F;
            zoom_ = 1.0F;
        }
        ImGui::SameLine();
        if (host::imgui_button("Side")) {
            yaw_ = 100.0F;
            pitch_ = 6.0F;
            zoom_ = 1.0F;
        }
        if (view == 5U)
            host::imgui_slider_float("Depth", &depth_, -100.0F, 100.0F);
        if (view == 3U || view == 4U)
            host::imgui_slider_float("Z slice", &slice_, 0.0F, 1.0F);
        host::imgui_slider_float(
            "Depth offset", &offset_, -0.09F, 0.09F, "%.3f",
            "Reset to compare the full approach. Zero puts the nozzles in one plane.");
        host::imgui_slider_float("Twist", &twist_, 0.0F, 3.0F);
        ImGui::Text("Dense grid  %u x %u x %u", extent_.width, extent_.height, extent_.depth);
    }

    void create(vulkan::Device& device, ProjectGpuServices&) override {
        check_device(device);
        const auto nx = static_cast<std::uint32_t>(std::stoul(width_));
        extent_ = {nx, nx * 2U / 3U, nx * 7U / 12U};
        dispatch_ = {nx / 8U, extent_.height / 4U, extent_.depth / 4U};
        std::printf("smoke_3d: %ux%ux%u cells, offset=%.4f twist=%.3f yaw=%.3f pitch=%.3f\n", nx,
                    extent_.height, extent_.depth, offset_, twist_, yaw_, pitch_);
        std::array<vulkan::DescriptorSetBindingConfig, 2U * Count> entries{};
        for (std::uint32_t i = 0; i < Count; ++i) {
            volumes_.emplace_back(device, common::volume_texture_config(extent_, formats[i], true));
            entries[i] = {.binding = i,
                          .type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                          .stage_flags =
                              VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_FRAGMENT_BIT};
            entries[i + Count] = {.binding = i + Count,
                                  .type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
                                  .stage_flags = VK_SHADER_STAGE_COMPUTE_BIT};
        }
        bindings_.emplace(device, vulkan::DescriptorSetInfo(entries));
        vulkan::DescriptorWriteBatch writes;
        for (std::uint32_t i = 0; i < Count; ++i) {
            const auto& v = volumes_[i];
            writes
                .combined_image_sampler(bindings_->set(), i, v.sampler().handle(), v.view(),
                                        VK_IMAGE_LAYOUT_GENERAL)
                .storage_image(bindings_->set(), i + Count, v.view());
        }
        writes.update(device);
        pipelines(device, kernels);
    }

    void reset(VkCommandBuffer cmd) override {
        const VkClearColorValue zero{};
        const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        for (const auto& volume : volumes_) {
            const auto image = volume.handle();
            vulkan::transition_image_layout(
                cmd, {
                         .image = image,
                         .aspect_mask = VK_IMAGE_ASPECT_COLOR_BIT,
                         .old_layout = VK_IMAGE_LAYOUT_UNDEFINED,
                         .new_layout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                         .dst_access_mask = VK_ACCESS_TRANSFER_WRITE_BIT,
                         .src_stage_mask = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                         .dst_stage_mask = VK_PIPELINE_STAGE_TRANSFER_BIT,
                     });
            vkCmdClearColorImage(cmd, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &zero, 1, &all);
            vulkan::transition_image_layout(
                cmd, {
                         .image = image,
                         .aspect_mask = VK_IMAGE_ASPECT_COLOR_BIT,
                         .old_layout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                         .new_layout = VK_IMAGE_LAYOUT_GENERAL,
                         .src_access_mask = VK_ACCESS_TRANSFER_WRITE_BIT,
                         .dst_access_mask = VK_ACCESS_SHADER_WRITE_BIT | VK_ACCESS_SHADER_READ_BIT,
                         .src_stage_mask = VK_PIPELINE_STAGE_TRANSFER_BIT,
                         .dst_stage_mask = VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT |
                                           VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                     });
        }
        light_dirty_ = false;
    }

    void step(VkCommandBuffer cmd, std::uint32_t tick) override {
        auto pc = constants(tick);
        dispatch(cmd, Predict, dispatch_, pc);
        dispatch(cmd, Correct, dispatch_, pc);
        dispatch(cmd, MeasureCurl, dispatch_, pc);
        dispatch(cmd, Feed, dispatch_, pc);
        dispatch(cmd, Divergence, dispatch_, pc);
        // Warm start. Each pair finishes in A. All reads for a single
        // iteration come from the immutable previous pressure field.
        for (unsigned pass = 0; pass < 26U; ++pass) {
            pc.step[2] = pass & 1U;
            dispatch(cmd, Pressure, dispatch_, pc);
        }
        dispatch(cmd, Project, dispatch_, pc);
        light_dirty_ = true;
    }

    void pose(float progress) override {
        heading_ = orbit_ * progress;
        shift_ = sweep_ * progress;
    }

    Constants constants(std::uint32_t tick) const override {
        return {.grid = {extent_.width, extent_.height, extent_.depth},
                .step = {tick, view},
                .options = {offset_, twist_, 0.28F, slice_},
                .camera = {yaw_ + heading_, pitch_, zoom_, depth_ + shift_}};
    }

    void prepare_draw(VkCommandBuffer cmd, std::uint32_t tick) override {
        if (!light_dirty_)
            return;
        dispatch(cmd, Illuminate, dispatch_, constants(tick));
        vulkan::record_compute_render_shader_write_barrier(cmd);
        light_dirty_ = false;
    }

    void inspect(ProjectGpuServices& gpu, const std::filesystem::path& folder,
                 std::uint32_t tick) override {
        static_cast<void>(gpu.submit_and_wait({
            .label = "smoke volume readback",
            .work =
                [&](vulkan::GpuOwnerContext& owner) {
                    const auto cells = VkDeviceSize(extent_.width) * extent_.height * extent_.depth;
                    vulkan::Buffer buffer(
                        owner.device(),
                        {
                            .size = cells * 8U,
                            .usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                            .memory_properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                                 VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                        });
                    for (const auto id : {Velocity, VelocityPrediction, Dye, Light}) {
                        vulkan::ImmediateCommands commands(owner);
                        const auto cmd = commands.command_buffer();
                        prepare_draw(cmd, tick);
                        const auto image = volumes_[id].handle();
                        vulkan::transition_image_layout(
                            cmd, {
                                     .image = image,
                                     .aspect_mask = VK_IMAGE_ASPECT_COLOR_BIT,
                                     .old_layout = VK_IMAGE_LAYOUT_GENERAL,
                                     .new_layout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                     .src_access_mask = VK_ACCESS_SHADER_WRITE_BIT,
                                     .dst_access_mask = VK_ACCESS_TRANSFER_READ_BIT,
                                     .src_stage_mask = VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                                     .dst_stage_mask = VK_PIPELINE_STAGE_TRANSFER_BIT,
                                 });
                        const VkBufferImageCopy copy{
                            .bufferOffset = 0,
                            .bufferRowLength = 0,
                            .bufferImageHeight = 0,
                            .imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1},
                            .imageOffset = {},
                            .imageExtent = extent_,
                        };
                        vkCmdCopyImageToBuffer(cmd, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                               buffer.handle(), 1, &copy);
                        vulkan::transition_image_layout(
                            cmd, {
                                     .image = image,
                                     .aspect_mask = VK_IMAGE_ASPECT_COLOR_BIT,
                                     .old_layout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                     .new_layout = VK_IMAGE_LAYOUT_GENERAL,
                                     .src_access_mask = VK_ACCESS_TRANSFER_READ_BIT,
                                     .dst_access_mask =
                                         VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT,
                                     .src_stage_mask = VK_PIPELINE_STAGE_TRANSFER_BIT,
                                     .dst_stage_mask = VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT |
                                                       VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                                 });
                        commands.submit_and_wait();
                        std::vector<std::uint8_t> raw(cells * (formats[id] == vector ? 8U : 4U));
                        buffer.download(raw.data(), raw.size());
                        const auto prefix = id == Velocity             ? "velocity-"
                                            : id == VelocityPrediction ? "tentative-"
                                            : id == Dye                ? "dye-"
                                                                       : "light-";
                        save_bytes(folder / (prefix + std::to_string(tick) + ".f16"), raw);
                    }
                },
        }));
    }

  private:
    std::string width_ = "240";
    float offset_ = -0.033F, twist_ = 1.5F, yaw_ = 10.0F, pitch_ = 6.0F;
    float zoom_ = 1.0F, slice_ = 0.5F, orbit_ = 0.0F, heading_ = 0.0F;
    float depth_ = 0.0F, sweep_ = 0.0F, shift_ = 0.0F;
    VkExtent3D extent_{};
    render::ComputeDispatchGroups dispatch_{};
    std::vector<render::Texture3D> volumes_;
    bool light_dirty_ = false;
};
} // namespace

std::unique_ptr<Scene> make_smoke_3d(const std::filesystem::path& shader_dir) {
    return std::make_unique<SmokeVolume>(shader_dir);
}
} // namespace cubey::projects::fluid::gas
