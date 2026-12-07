#!/usr/bin/env python3
"""Capture synchronized dye, velocity, and projection films for one native plume."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil

from capture_native import (
    BUILD, ROOT, compile_overlay, native_revision, replace_once, run,
    verify_native_sources_are_at_head,
)


SIMULATION = Path("projects/fluid/sim/smoke_2d")
INJECTORS = SIMULATION / "smoke_2d_injectors.cpp"
RESOURCES = SIMULATION / "smoke_2d_gpu_resources.cpp"
RENDER_SHADER = SIMULATION / "shaders/smoke_2d_render.frag"
FRAME_COUNT = 180
FPS = 30
WIDTH, HEIGHT = 800, 716
STOP_SECONDS = 1.55
PROJECTION_PATCH = (218, 230, 64, 110)


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def make_overlay(output):
    overlay = output / "native-overlay"
    shaders = overlay / "shaders"
    shutil.copytree(BUILD / "projects/fluid/smoke_2d/shaders", shaders)
    editor_shader = Path(__file__).with_name("single_plume_render.glsl")
    combined_shader = overlay / "single_plume.frag"
    combined_shader.write_text(
        (ROOT / RENDER_SHADER).read_text().split("void main()", 1)[0] + editor_shader.read_text()
    )
    run(["rtk", "proxy", "glslangValidator", f"-I{ROOT / 'shaders'}", "-V",
         str(combined_shader), "-o", str(shaders / "smoke_2d_render.frag.spv")])

    injectors = (ROOT / INJECTORS).read_text()
    injectors = replace_once(injectors, "#include <cstdint>\n",
                             "#include <cstdint>\n#include <cstdlib>\n", "injector includes")
    function = "std::vector<Smoke2DInjectorGpu> create_bowed_plumes_injectors(float scene_time_seconds) {"
    injectors = replace_once(injectors, function, function + f"""
    if (std::getenv("CUBEY_SINGLE_PLUME_CAPTURE") != nullptr) {{
        const float active = pulse(0.0F, 0.14F, 1.36F, {STOP_SECONDS}F, scene_time_seconds);
        return {{make_bowed_plumes_source(0.5F, 0.76F, 0.048F, 14.0F, 0.0F, -1.85F,
                                         kBowedPlumesCyan, active)}};
    }}""", "single source fixture")
    resources = replace_once((ROOT / RESOURCES).read_text(),
                             "std::filesystem::path(CUBEY_SMOKE_2D_SHADER_DIR)",
                             f"std::filesystem::path({json.dumps(str(shaders))})",
                             "isolated shader directory")
    files = {}
    for source, content in ((INJECTORS, injectors), (RESOURCES, resources)):
        path = overlay / source.name
        path.write_text(content)
        files[source.as_posix()] = path
    return compile_overlay(files, output)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="a fresh destination for the overlay and films")
    args = parser.parse_args()
    output = args.output.resolve()
    output.mkdir(parents=True)
    source_hashes = verify_native_sources_are_at_head([INJECTORS, RESOURCES, RENDER_SHADER])
    executable = make_overlay(output)
    env = {**os.environ, "CUBEY_SINGLE_PLUME_CAPTURE": "1", "VK_LAYER_VALIDATE_SYNC": "1"}
    assets = {}
    for name, view in (("flow", "dye"), ("projection", "divergence")):
        master = output / f"{name}-native.mp4"
        argv = [str(executable), "--smoke-scene", "bowed-plumes", "--headless", "--capture", "video",
                "--frames", str(FRAME_COUNT), "--fps", str(FPS), "--width", str(WIDTH),
                "--height", str(HEIGHT), "--grid-width", "512", "--grid-height", "512",
                "--smoke-vorticity", "5", "--debug-view", view, "--require-validation",
                "--anti-aliasing", "off", "--output", str(master)]
        log = run(["rtk", "proxy", *argv], env=env, capture=True)
        (output / f"{name}-native.log").write_text(log.stdout + log.stderr)
        film = output / f"smoke-2d-single-plume-{name}.mp4"
        poster = film.with_suffix(".webp")
        encode = ["rtk", "proxy", "ffmpeg", "-v", "error", "-i", str(master)]
        if name == "projection":
            x, y, width, height = PROJECTION_PATCH
            boxes = [
                f"drawbox=x={x + offset}:y={y}:w={width}:h={height}:color=0xF5E9D2@0.85:t=3"
                for offset in (0, WIDTH // 2)
            ]
            encode += ["-vf", ",".join(boxes)]
        run([*encode, "-an", "-c:v", "libx264", "-crf", "20", "-pix_fmt", "yuv420p",
             "-movflags", "+faststart", str(film)])
        run(["rtk", "proxy", "ffmpeg", "-v", "error", "-ss", "2.4", "-i", str(film),
             "-frames:v", "1", "-quality", "86", str(poster)])
        for path in (film, poster):
            assets[path.name] = {"bytes": path.stat().st_size, "sha256": sha256(path),
                                 "source": master.name, "sourceSha256": sha256(master)}
    receipt = {
        "sourceRevision": native_revision(),
        "sourceSha256": source_hashes,
        "captureSource": os.path.relpath(output, ROOT),
        "binarySha256": sha256(executable),
        "shaderSha256": sha256(output / "native-overlay/shaders/smoke_2d_render.frag.spv"),
        "fps": FPS, "frames": FRAME_COUNT, "width": WIDTH, "height": HEIGHT, "grid": 512,
        "simulationStepSeconds": 1 / 60, "sourceOffVideoSeconds": STOP_SECONDS,
        "rasterCropUv": [0.255, 0.015, 0.49, 0.88],
        "projectionFocusPixelsInEachPanel": PROJECTION_PATCH,
        "syncValidation": True, "divergenceDisplayLimit": 0.125, "assets": assets,
    }
    (output / "smoke-2d-single-plume.json").write_text(json.dumps(receipt, indent=2) + "\n")


if __name__ == "__main__":
    main()
