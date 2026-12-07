#!/usr/bin/env python3
"""Build an isolated Smoke 2D readback overlay and capture one native tick."""

from __future__ import annotations

import hashlib
import argparse
import json
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[3]
OUTPUT = ROOT / "outputs/site/smoke-2d-pressure-prototype"
BUILD = ROOT / "build/dev"
COMMANDS_REL = Path("projects/fluid/sim/smoke_2d/smoke_2d_commands.cpp")
APP_REL = Path("projects/fluid/sim/smoke_2d/smoke_2d_app.cpp")
STUDY_TICK_ENV = "CUBEY_SMOKE_STUDY_TICK"
STUDY_DIR_ENV = "CUBEY_SMOKE_STUDY_OUTPUT_DIR"


def run(args: list[str], *, cwd: Path = ROOT, env: dict[str, str] | None = None,
        capture: bool = False) -> subprocess.CompletedProcess[str]:
    printable = shlex.join(args)
    print(f"+ {printable}", flush=True)
    return subprocess.run(
        args,
        cwd=cwd,
        env=env,
        check=True,
        text=True,
        capture_output=capture,
    )


def replace_once(text: str, old: str, new: str, label: str) -> str:
    count = text.count(old)
    if count != 1:
        raise RuntimeError(f"expected one {label} anchor, found {count}")
    return text.replace(old, new, 1)


def native_revision() -> str:
    return run(["rtk", "git", "rev-parse", "HEAD"], capture=True).stdout.strip()


def verify_native_sources_are_at_head(paths: list[Path]) -> dict[str, str]:
    hashes: dict[str, str] = {}
    for relative in paths:
        on_disk = (ROOT / relative).read_bytes()
        from_head = run(
            ["rtk", "proxy", "git", "show", f"HEAD:{relative.as_posix()}"],
            capture=True,
        ).stdout.encode()
        if on_disk != from_head:
            raise RuntimeError(
                f"{relative} differs from HEAD; stop instead of building against mixed source"
            )
        hashes[relative.as_posix()] = hashlib.sha256(on_disk).hexdigest()
    return hashes


def instrument_overlay(run_root: Path) -> dict[str, Path]:
    overlay_root = run_root / "native-overlay"
    source_root = overlay_root / "projects/fluid/sim/smoke_2d"
    source_root.mkdir(parents=True, exist_ok=True)
    overlay_files: dict[str, Path] = {}
    for relative in (COMMANDS_REL, APP_REL):
        destination = source_root / relative.name
        shutil.copyfile(ROOT / relative, destination)
        overlay_files[relative.as_posix()] = destination

    commands_path = overlay_files[COMMANDS_REL.as_posix()]
    commands = commands_path.read_text()
    commands = replace_once(
        commands,
        "#include <cstdint>\n",
        "#include <cstdint>\n#include <cstdlib>\n",
        "commands include",
    )
    vorticity_boundary = '''    record_profiled_dispatch(recorder, vorticity_pipeline, resources.vorticity_descriptor_set(),
                             groups, push_constants, profiler, frame_slot_index, "vorticity");

    record_compute_barrier(command_buffer);

    const cubey::render::ComputePipelineResource& divergence_pipeline ='''
    vorticity_capture = '''    record_profiled_dispatch(recorder, vorticity_pipeline, resources.vorticity_descriptor_set(),
                             groups, push_constants, profiler, frame_slot_index, "vorticity");

    record_compute_barrier(command_buffer);

    const char* study_tick_text = std::getenv("CUBEY_SMOKE_STUDY_TICK");
    if (study_tick_text != nullptr &&
        std::strtoull(study_tick_text, nullptr, 10) == frame.frame_index) {
        cubey::vulkan::record_shader_write_barrier(
            command_buffer, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_ACCESS_TRANSFER_READ_BIT);
        const VkBufferCopy study_snapshot{
            .srcOffset = 0,
            .dstOffset = 0,
            .size = resources.field_a().size(),
        };
        vkCmdCopyBuffer(command_buffer, resources.field_a().handle(),
                        resources.field_temp().handle(), 1, &study_snapshot);
        cubey::vulkan::record_transfer_write_barrier(
            command_buffer,
            VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT,
            VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT |
                VK_ACCESS_TRANSFER_READ_BIT);
    }

    const cubey::render::ComputePipelineResource& divergence_pipeline ='''
    commands_path.write_text(
        replace_once(commands, vorticity_boundary, vorticity_capture, "vorticity capture point")
    )

    app_path = overlay_files[APP_REL.as_posix()]
    app = app_path.read_text()
    app = replace_once(
        app,
        "#include <cstdint>\n",
        "#include <cstdint>\n#include <cstdlib>\n#include <filesystem>\n#include <fstream>\n#include <iomanip>\n#include <span>\n#include <string>\n",
        "app includes",
    )
    utility_boundary = "using cubey::host::FrameStatsSnapshot;\n\nclass Smoke2DApp {"
    utility = '''using cubey::host::FrameStatsSnapshot;

[[nodiscard]] std::uint64_t study_capture_tick() {
    const char* text = std::getenv("CUBEY_SMOKE_STUDY_TICK");
    if (text == nullptr) {
        return 0;
    }
    char* end = nullptr;
    const unsigned long long value = std::strtoull(text, &end, 10);
    return end != text && *end == '\\0' ? static_cast<std::uint64_t>(value) : 0;
}

void write_study_bytes(const std::filesystem::path& directory, const char* name,
                       std::span<const std::uint8_t> bytes) {
    std::ofstream output(directory / name, std::ios::binary);
    if (!output) {
        throw std::runtime_error("could not open Smoke 2D study capture output");
    }
    output.write(reinterpret_cast<const char*>(bytes.data()),
                 static_cast<std::streamsize>(bytes.size()));
    if (!output) {
        throw std::runtime_error("could not write Smoke 2D study capture output");
    }
}

class Smoke2DApp {'''
    app = replace_once(app, utility_boundary, utility, "app utility insertion")
    readback_boundary = '''        }));
        const std::uint64_t frame_index = profile_frame_index(frame);
        if (should_record_smoke_2d_diagnostics(profile_recorder, smoke_config_, frame_index)) {'''
    readback_capture = '''        }));
        const std::uint64_t frame_index = profile_frame_index(frame);
        if (study_capture_tick() == frame.frame_index && frame.frame_index != 0) {
            const char* output_directory = std::getenv("CUBEY_SMOKE_STUDY_OUTPUT_DIR");
            if (output_directory == nullptr || *output_directory == '\\0') {
                throw std::runtime_error("Smoke 2D study capture directory is not set");
            }
            const std::filesystem::path directory(output_directory);
            std::filesystem::create_directories(directory);
            const std::vector<std::uint8_t> field_pre = gpu.readback_buffer(
                resources_.field_temp().handle(), resources_.field_temp().size(),
                "smoke_2d study pre-projection field readback");
            const std::vector<std::uint8_t> field_post = gpu.readback_buffer(
                resources_.field_a().handle(), resources_.field_a().size(),
                "smoke_2d study post-projection field readback");
            const std::vector<std::uint8_t> divergence = gpu.readback_buffer(
                resources_.divergence().handle(), resources_.divergence().size(),
                "smoke_2d study native divergence readback");
            const bool final_pressure_is_a =
                smoke_config_.pressure_solver == Smoke2DPressureSolver::RedBlackGaussSeidel ||
                (smoke_config_.pressure_iterations % 2U) == 0;
            const cubey::vulkan::Buffer& pressure_buffer =
                final_pressure_is_a ? resources_.pressure_a() : resources_.pressure_b();
            const std::vector<std::uint8_t> pressure = gpu.readback_buffer(
                pressure_buffer.handle(), pressure_buffer.size(),
                "smoke_2d study native pressure readback");
            write_study_bytes(directory, "field_pre_projection.bin", field_pre);
            write_study_bytes(directory, "field_post_projection.bin", field_post);
            write_study_bytes(directory, "divergence_pre_projection.bin", divergence);
            write_study_bytes(directory, "pressure_solved.bin", pressure);
            const auto* injector_data = reinterpret_cast<const std::uint8_t*>(injector_gpu_.data());
            const std::span<const std::uint8_t> injector_bytes(
                injector_data, injector_gpu_.size() * sizeof(Smoke2DInjectorGpu));
            write_study_bytes(directory, "injectors.bin", injector_bytes);
            std::ofstream settings(directory / "native-settings.json");
            settings << std::setprecision(17) << "{\\n"
                     << "  \\"tick\\": " << frame.frame_index << ",\\n"
                     << "  \\"simulation_elapsed_seconds\\": " << frame.elapsed_seconds << ",\\n"
                     << "  \\"scene_clock_seconds\\": " << bowed_plumes_elapsed_seconds_ << ",\\n"
                     << "  \\"solver_delta_seconds\\": " << frame.delta_seconds << ",\\n"
                     << "  \\"grid_width\\": " << smoke_config_.grid_width << ",\\n"
                     << "  \\"grid_height\\": " << smoke_config_.grid_height << ",\\n"
                     << "  \\"pressure_solver\\": \\""
                     << smoke_2d_pressure_solver_name(smoke_config_.pressure_solver) << "\\",\\n"
                     << "  \\"pressure_iterations\\": " << smoke_config_.pressure_iterations << ",\\n"
                     << "  \\"dye_decay_per_second\\": " << smoke_config_.dye_decay_per_second << ",\\n"
                     << "  \\"velocity_decay_per_second\\": " << smoke_config_.velocity_decay_per_second << ",\\n"
                     << "  \\"vorticity_strength\\": " << smoke_config_.vorticity_strength << ",\\n"
                     << "  \\"advection_strength\\": " << smoke_config_.advection_strength << ",\\n"
                     << "  \\"scene\\": \\""
                     << smoke_2d_scene_name(smoke_config_.scene) << "\\"\\n"
                     << "}\\n";
            if (!settings) {
                throw std::runtime_error("could not write Smoke 2D study settings");
            }
        }
        if (should_record_smoke_2d_diagnostics(profile_recorder, smoke_config_, frame_index)) {'''
    app_path.write_text(
        replace_once(app, readback_boundary, readback_capture, "post-step readback point")
    )
    return overlay_files


def compile_overlay(overlay_files: dict[str, Path], run_root: Path) -> Path:
    cache = (BUILD / "CMakeCache.txt").read_text()
    if f"CMAKE_HOME_DIRECTORY:INTERNAL={ROOT}" not in cache:
        raise RuntimeError("build/dev is not configured from this checkout")

    compile_database = json.loads((BUILD / "compile_commands.json").read_text())
    object_root = run_root / "native-overlay/objects"
    object_root.mkdir(parents=True, exist_ok=True)
    object_map: dict[str, Path] = {}
    for entry in compile_database:
        source = Path(entry["file"])
        key = os.path.relpath(source, ROOT)
        if key not in overlay_files or "cubey_project_smoke_2d.dir/" not in entry["output"]:
            continue
        argv = shlex.split(entry["command"])
        source_arg = str(source)
        if source_arg not in argv:
            raise RuntimeError(f"compile command has no source argument for {source}")
        output_index = argv.index("-o") + 1
        original_object = argv[output_index]
        object_path = object_root / source.with_suffix(".o").name
        object_path.parent.mkdir(parents=True, exist_ok=True)
        argv[output_index] = str(object_path)
        argv[argv.index(source_arg)] = str(overlay_files[key])
        run(["rtk", "proxy", *argv], cwd=Path(entry["directory"]))
        object_map[original_object] = object_path
    if len(object_map) != len(overlay_files):
        raise RuntimeError(f"expected {len(overlay_files)} overlay units, compiled {len(object_map)}")

    listing = run(
        ["rtk", "proxy", "ninja", "-C", str(BUILD), "-t", "commands",
         "projects/fluid/smoke_2d/smoke_2d"],
        capture=True,
    ).stdout
    link_lines = [line for line in listing.splitlines()
                  if " -o projects/fluid/smoke_2d/smoke_2d " in line]
    if not link_lines:
        raise RuntimeError("could not recover the exact Smoke 2D link command")
    line = link_lines[-1]
    command_text = line.split("&&", 1)[1].rsplit("&&", 1)[0].strip()
    argv = shlex.split(command_text)
    link_output = run_root / "native-overlay/smoke_2d"
    replaced_output = False
    filtered: list[str] = []
    index = 0
    while index < len(argv):
        token = argv[index]
        if token == "-Xlinker" and index + 1 < len(argv) and argv[index + 1].startswith(
            "--dependency-file="
        ):
            index += 2
            continue
        if token == "-o" and index + 1 < len(argv):
            filtered.extend((token, str(link_output)))
            replaced_output = True
            index += 2
            continue
        filtered.append(str(object_map.get(token, token)))
        index += 1
    if not replaced_output:
        raise RuntimeError("link command does not have an output argument")
    link_output.parent.mkdir(parents=True, exist_ok=True)
    run(["rtk", "proxy", *filtered], cwd=BUILD)
    return link_output


def capture(binary: Path, tick: int, output_png: Path, raw_dir: Path,
            *, instrument: bool) -> str:
    output_png.parent.mkdir(parents=True, exist_ok=True)
    raw_dir.mkdir(parents=True, exist_ok=True)
    env = os.environ.copy()
    env.pop(STUDY_TICK_ENV, None)
    env.pop(STUDY_DIR_ENV, None)
    env["VK_LAYER_VALIDATE_SYNC"] = "1"
    if instrument:
        env[STUDY_TICK_ENV] = str(tick)
        env[STUDY_DIR_ENV] = str(raw_dir.resolve())
    args = [
        "rtk", str(binary), "--smoke-scene", "bowed-plumes",
        "--grid-width", "1024", "--grid-height", "1024", "--headless",
        "--frames", str(tick), "--width", "1024", "--height", "1024",
        "--smoke-pressure-solver", "jacobi", "--smoke-pressure-iterations", "40",
        "--debug-view", "dye", "--require-validation", "--anti-aliasing", "off",
        "--output", str(output_png.resolve()),
    ]
    result = run(args, env=env, capture=True)
    log_path = output_png.with_suffix(".log")
    log_path.write_text(result.stdout + result.stderr)
    return result.stdout + result.stderr


def decode_rgba(path: Path) -> bytes:
    result = subprocess.run(
        ["rtk", "proxy", "ffmpeg", "-v", "error", "-i", str(path), "-f", "rawvideo",
         "-pix_fmt", "rgba", "pipe:1"],
        cwd=ROOT,
        check=True,
        capture_output=True,
    )
    return result.stdout


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("tick", nargs="?", type=int, default=110)
    parser.add_argument("--output", type=Path)
    arguments = parser.parse_args()
    tick = arguments.tick
    if tick < 1 or tick > 255:
        raise SystemExit("tick must be in 1..255")
    run_root = (arguments.output or OUTPUT / f"capture-tick-{tick}").resolve()
    try:
        run_root.mkdir(parents=True)
    except FileExistsError:
        raise SystemExit(f"output directory already exists: {run_root}") from None
    native_hashes = verify_native_sources_are_at_head([COMMANDS_REL, APP_REL])
    revision = native_revision()
    overlay_files = instrument_overlay(run_root)
    binary = compile_overlay(overlay_files, run_root)

    baseline_png = run_root / "ordinary-baseline.png"
    native_png = run_root / "native-dye.png"
    raw_dir = run_root / "raw"
    baseline_log = capture(binary, tick, baseline_png, run_root / "unused-baseline-raw",
                           instrument=False)
    instrumented_log = capture(binary, tick, native_png, raw_dir, instrument=True)
    expected_files = [
        "field_pre_projection.bin", "field_post_projection.bin",
        "divergence_pre_projection.bin", "pressure_solved.bin", "injectors.bin",
        "native-settings.json",
    ]
    missing = [name for name in expected_files if not (raw_dir / name).is_file()]
    if missing:
        raise RuntimeError(f"instrumented native capture missed expected outputs: {missing}")
    baseline_pixels = decode_rgba(baseline_png)
    captured_pixels = decode_rgba(native_png)
    if baseline_pixels != captured_pixels:
        raise RuntimeError("instrumented snapshot changed the ordinary native dye pixels")

    metadata = {
        "source_commit": revision,
        "native_source_sha256": native_hashes,
        "overlay_source_sha256": {
            name: hashlib.sha256(path.read_bytes()).hexdigest()
            for name, path in overlay_files.items()
        },
        "binary_sha256": hashlib.sha256(binary.read_bytes()).hexdigest(),
        "tick": tick,
        "ordinary_output_pixel_identity": "exact RGBA bytes match without/with snapshot copy",
        "runtime_log": os.path.relpath(native_png.with_suffix(".log"), ROOT),
        "baseline_log": os.path.relpath(baseline_png.with_suffix(".log"), ROOT),
        "instrumented_runtime": instrumented_log.strip().splitlines()[-1],
        "baseline_runtime": baseline_log.strip().splitlines()[-1],
        "raw_directory": os.path.relpath(raw_dir, ROOT),
        "native_dye_png": os.path.relpath(native_png, ROOT),
        "validation_sync_env": "VK_LAYER_VALIDATE_SYNC=1 for baseline and instrumented runs",
    }
    (run_root / "capture-provenance.json").write_text(json.dumps(metadata, indent=2) + "\n")
    print(json.dumps(metadata, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
