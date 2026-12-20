#include "gas_scene.h"

#include <cubey/engine/project_runtime.h>
#include <cubey/host/configured_app.h>
#include <cubey/host/headless_png_host.h>
#include <cubey/host/imgui_helpers.h>
#include <cubey/host/windowed_app.h>
#include <cubey/render/render_graph.h>
#include <cubey/render/render_graph_frame.h>
#include <cubey/vulkan/gpu_timestamps.h>
#include <cubey/vulkan/immediate_commands.h>
#include <cubey/vulkan/memory_barriers.h>

#include <imgui.h>

#include <algorithm>
#include <cstdio>
#include <stdexcept>
#include <utility>

namespace cubey::projects::fluid::gas {
namespace {
constexpr double kTickRate = 30.0;
constexpr auto kQueues = VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT;

config::Schema schema(Playback& playback, Scene& scene) {
    using config::ValueType;
    auto builder =
        config::Schema::builder().compose(host::common_run_config_schema(playback.common));
    builder
        .bind(option("pre_roll", "Pre-roll", "Run this many ticks before capturing a frame.",
                     ValueType::UInt32, {.has_max = true, .max = 10000}),
              playback.pre_roll)
        .bind(option("freeze", "Freeze", "Hold the state reached by pre-roll.", ValueType::Bool),
              playback.freeze)
        .bind(option("debug_view", "Field", "Initial display field.", ValueType::Enum, {},
                     scene.views),
              playback.view)
        .bind(option("dump_dir", "Readback", "Write post-projection fields in headless mode.",
                     ValueType::Path),
              playback.dump_dir)
        .bind(option("dump_first", "First tick", "First readback tick.", ValueType::UInt32),
              playback.dump_first)
        .bind(option("dump_last", "Last tick", "Last readback tick, inclusive.", ValueType::UInt32),
              playback.dump_last);
    scene.options(builder);
    return std::move(builder).build();
}

class App {
  public:
    App(Playback config, std::unique_ptr<Scene> scene)
        : config_(std::move(config)), scene_(std::move(scene)), paused_(config_.freeze) {}

    int start() {
        const auto& views = scene_->views;
        const auto selected = std::find(views.begin(), views.end(), config_.view);
        if (selected == views.end())
            throw std::runtime_error("unknown view");
        scene_->view = static_cast<std::uint32_t>(selected - views.begin());
        if (!config_.dump_dir.empty()) {
            if (!config_.common.headless || config_.dump_first == 0 ||
                config_.dump_first > config_.dump_last) {
                throw std::runtime_error("use a positive headless readback range");
            }
            std::filesystem::create_directories(config_.dump_dir);
        }
        return config_.common.headless ? capture() : window();
    }

  private:
    void create(vulkan::Device& device, vulkan::GpuRuntime& gpu, std::uint32_t slots) {
        std::printf("%s: device=%s, tick rate=30 Hz\n", scene_->name.c_str(), device.device_name());
        runtime_.attach_gpu_if_needed(gpu);
        scene_->create(device, runtime_.gpu());
        timings_.emplace(device, slots, 2);
        advance_immediate(true);
        for (std::uint32_t i = 0; i < config_.pre_roll; ++i)
            advance_immediate(false);
    }

    void shutdown() {
        graph_.clear();
        timings_.reset();
        scene_.reset();
        runtime_.detach_gpu_if_attached();
    }

    // State and scratch storage persist across swapchain frames. A new tick may
    // reuse them only after the preceding frame has finished sampling the state.
    void advance(VkCommandBuffer cmd, bool reset) {
        vulkan::record_memory_barrier(
            cmd,
            {
                .src_stage =
                    VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                .dst_stage = VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT,
                .src_access = VK_ACCESS_SHADER_WRITE_BIT,
                .dst_access = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT |
                              VK_ACCESS_TRANSFER_WRITE_BIT,
            });
        if (reset) {
            tick_ = 0;
            scene_->reset(cmd);
        } else {
            scene_->step(cmd, ++tick_);
        }
        vulkan::record_compute_render_shader_write_barrier(cmd);
    }

    void log_results(vulkan::GpuTimestampProfiler& profiler, std::uint32_t slot) const {
        profiler.collect(slot);
        if (!config_.common.print_frame_stats)
            return;
        for (const auto& t : profiler.latest_timings()) {
            std::printf("gas gpu %s %.5f ms\n", t.label.c_str(), t.milliseconds);
        }
    }

    void advance_immediate(bool reset) {
        auto& gpu = runtime_.gpu();
        static_cast<void>(gpu.submit_and_wait({
            .label = "gas solver tick",
            .work =
                [&](vulkan::GpuOwnerContext& context) {
                    vulkan::ImmediateCommands commands(context);
                    const auto cmd = commands.command_buffer();
                    auto* profiler = profile_sim_ && !reset ? &*profile_sim_ : nullptr;
                    if (profiler)
                        profiler->begin_frame(cmd, 0);
                    vulkan::GpuTimestampScope scope(profiler, cmd, 0, "simulation");
                    advance(cmd, reset);
                    scope.end();
                    commands.submit_and_wait();
                    if (profiler)
                        log_results(*profiler, 0);
                },
        }));
        if (!reset && !config_.dump_dir.empty() && tick_ >= config_.dump_first &&
            tick_ <= config_.dump_last) {
            scene_->inspect(gpu, config_.dump_dir, tick_);
        }
    }

    int capture() {
        const auto& common = config_.common;
        host::HeadlessPngHostCallbacks callbacks;
        callbacks.create_resources = [this](host::HeadlessPngContext& context) {
            if (config_.common.print_frame_stats)
                profile_sim_.emplace(context.device(), 1, 1);
            create(context.device(), context.gpu(),
                   host::headless_capture_frame_slot_count(config_.common));
            const auto& target = context.render_target();
            scene_->resize(context.device(), target.format, target.extent);
        };
        host::install_headless_simulation_driver(
            callbacks, common,
            {
                .png_frame_count = common.frames ? common.frames : scene_->duration / 2U,
                .png_timing =
                    [](std::uint64_t frame) {
                        return FrameTiming{1.0 / kTickRate, static_cast<double>(frame) / kTickRate,
                                           frame};
                    },
                .simulate_frame =
                    [this](host::HeadlessPngContext&, const host::HeadlessCaptureFrame&) {
                        if (!paused_)
                            advance_immediate(false);
                    },
            });
        callbacks.record_frame =
            [this](host::HeadlessPngContext&, const host::HeadlessCaptureFrame& frame,
                   VkCommandBuffer cmd, const host::HeadlessRenderTarget& target) {
                const auto slot = frame.frame_slot.index;
                log_results(*timings_, slot);
                timings_->begin_frame(cmd, slot);
                vulkan::GpuTimestampScope scope(&*timings_, cmd, slot, "render");
                scene_->pose(host::headless_capture_progress(frame));
                scene_->draw(cmd, target, tick_);
            };
        callbacks.shutdown = [this](host::HeadlessPngContext&) {
            // The host also calls shutdown after partial creation failures.
            if (timings_) {
                const auto count = host::headless_capture_frame_slot_count(config_.common);
                for (std::uint32_t i = 0; i < count; ++i)
                    log_results(*timings_, i);
            }
            std::printf("gas final tick %u\n", tick_);
            profile_sim_.reset();
            shutdown();
        };
        host::HeadlessPngHostConfig settings;
        settings.run_config = common;
        settings.required_queue_flags = kQueues;
        return host::HeadlessPngHost(std::move(settings), std::move(callbacks)).run();
    }

    void panel() {
        if (host::begin_control_panel(scene_->title.c_str())) {
            host::imgui_checkbox("Paused", &paused_, "Space pauses the simulation.");
            ImGui::SameLine();
            if (host::imgui_button("Reset", "R restarts the same scene."))
                reset_ = true;
            ImGui::SameLine();
            if (host::imgui_button("Step", "Advance one tick and hold.")) {
                paused_ = true;
                single_step_ = true;
            }
            ImGui::Text("Tick %u   %.2f s", tick_, static_cast<double>(tick_) / kTickRate);
            host::imgui_checkbox("Replay", &replay_, "Restart the scene after its last tick.");
            const auto& views = scene_->views;
            if (ImGui::BeginCombo("Field (D)", views.at(scene_->view).c_str())) {
                for (std::uint32_t i = 0; i < views.size(); ++i)
                    if (ImGui::Selectable(views[i].c_str(), scene_->view == i))
                        scene_->view = i;
                ImGui::EndCombo();
            }
            scene_->panel(tick_);
            for (const auto& time : timings_->latest_timings())
                ImGui::Text("GPU %s  %.2f ms", time.label.c_str(), time.milliseconds);
        }
        ImGui::End();
    }

    void record_window(host::WindowedAppContext& context, const host::WindowedRenderFrame& frame) {
        const auto cmd = frame.command_buffer;
        const auto slot = frame.frame_slot.index;
        log_results(*timings_, slot);
        const vulkan::CommandRecorder recorder(cmd);
        recorder.begin(VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);
        timings_->begin_frame(cmd, slot);
        if (paused_ || reset_)
            elapsed_ = 0.0;
        else
            elapsed_ += std::min(frame.timing.delta_seconds, 0.1) * kTickRate;
        if (reset_ || (replay_ && !paused_ && tick_ >= scene_->duration))
            advance(cmd, true);
        reset_ = false;
        if (single_step_ || elapsed_ >= 1.0) {
            vulkan::GpuTimestampScope scope(&*timings_, cmd, slot, "simulation");
            if (single_step_)
                advance(cmd, false);
            while (elapsed_ >= 1.0) {
                advance(cmd, false);
                elapsed_ -= 1.0;
            }
            single_step_ = false;
        }
        render::RenderGraphBuilder builder;
        const auto target = frame.color_target;
        const auto color = builder.import_color_target(
            "backbuffer", target, render::render_graph_acquired_color_texture_state(),
            render::render_graph_present_texture_state());
        builder.add_pass("gas volume", render::RenderGraphQueueDomain::Graphics)
            .write_color(color)
            .execute([&](const render::RenderGraphExecutionContext&) {
                vulkan::GpuTimestampScope scope(&*timings_, cmd, slot, "render");
                scene_->draw(cmd, target, tick_);
            });
        graph_.record(
            {.device = &context.device(),
             .command_buffer = cmd,
             .frame_slot = frame.frame_slot,
             .label = "gas window",
             .command_buffer_mode = render::RenderGraphCommandBufferMode::AlreadyRecording},
            builder.compile());
        recorder.end("gas window");
    }

    int window() {
        host::WindowedAppCallbacks callbacks;
        callbacks.create_global_resources = [this](host::WindowedAppContext& c) {
            create(c.device(), c.gpu(), c.frame_slot_count());
        };
        callbacks.create_swapchain_resources = [this](host::WindowedAppContext& c) {
            scene_->resize(c.device(), c.swapchain().format(), c.swapchain().extent());
            graph_.resize(c.frame_slot_count());
        };
        callbacks.destroy_swapchain_resources = [this](host::WindowedAppContext&) {
            graph_.clear();
            scene_->drop_target();
        };
        callbacks.update = [this](host::WindowedAppContext& c, const FrameTiming&) {
            const auto input = c.filtered_input();
            if (input.key_pressed(input::Key::Space))
                paused_ = !paused_;
            if (input.key_pressed(input::Key::R))
                reset_ = true;
            if (input.key_pressed(input::Key::D))
                scene_->view =
                    (scene_->view + 1U) % static_cast<std::uint32_t>(scene_->views.size());
            scene_->controls(input);
        };
        callbacks.draw_ui = [this](host::WindowedAppContext&) { panel(); };
        callbacks.record_frame = [this](host::WindowedAppContext& c,
                                        const host::WindowedRenderFrame& f) {
            record_window(c, f);
        };
        callbacks.shutdown = [this](host::WindowedAppContext&) { shutdown(); };
        const auto app_name = scene_->name;
        return host::run_windowed_app({.run_config = config_.common,
                                       .app_name = app_name.c_str(),
                                       .ready_status = "rendering gas simulation",
                                       .required_queue_flags = kQueues,
                                       .swapchain_image_usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
                                       .require_dynamic_rendering = true,
                                       .close_on_escape = true},
                                      std::move(callbacks));
    }

    Playback config_;
    std::unique_ptr<Scene> scene_;
    ProjectRuntimeAdapter runtime_{1};
    render::RenderGraphFrameExecutor graph_;
    std::optional<vulkan::GpuTimestampProfiler> timings_, profile_sim_;
    bool paused_ = false;
    bool reset_ = false;
    bool single_step_ = false;
    bool replay_ = true;
    std::uint32_t tick_ = 0;
    double elapsed_ = 0.0;
};
} // namespace

int run(int argc, char** argv, std::unique_ptr<Scene> scene) {
    const auto name = scene->name;
    const auto title = scene->title;
    return host::run_configured_app(
        argc, argv, {.app_name = name.c_str(), .default_title = title.c_str()},
        [&](int count, char** args, config::ParseResult* result) {
            return host::parse_configured_app<Playback>(
                count, args, [&](Playback& p) { return schema(p, *scene); }, result);
        },
        [&](const Playback& playback) { return App(playback, std::move(scene)).start(); });
}
} // namespace cubey::projects::fluid::gas
