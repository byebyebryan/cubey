#!/usr/bin/env python3
"""Capture and compose the single-plume curl and confinement comparison films."""

from __future__ import annotations

import argparse
import json
import os
from pathlib import Path

from capture_native import ROOT, native_revision, run, verify_native_sources_are_at_head
from capture_single_plume import (
    FRAME_COUNT,
    FPS,
    HEIGHT,
    INJECTORS,
    RESOURCES,
    RENDER_SHADER,
    STOP_SECONDS,
    WIDTH,
    make_overlay,
    sha256,
)


SIMULATION = Path("projects/fluid/sim/smoke_2d")
SHADER_DIR = SIMULATION / "shaders"
NATIVE_SHADER_SOURCES = sorted(
    path.relative_to(ROOT) for path in (ROOT / SHADER_DIR).glob("*.comp")
)
CURL_SHADER = SHADER_DIR / "smoke_2d_curl.comp"
CONFINEMENT_SHADER = SHADER_DIR / "smoke_2d_vorticity.comp"
GRID = 512
RENDER_SHADER_NAME = "smoke_2d_render.frag"
PANEL_SHADER = Path(__file__).with_name("vorticity_render.glsl")


def relative(path: Path) -> str:
    try:
        return path.resolve().relative_to(ROOT).as_posix()
    except ValueError:
        return str(path.resolve())


def build_vorticity_shader(output: Path) -> Path:
    overlay = output / "native-overlay"
    shader_source = overlay / "single_plume.frag"
    shader = shader_source.read_text()
    start = shader.rindex("    vec3 color;")
    stop = shader.index("    if (abs(raster.x", start)
    replacement = PANEL_SHADER.read_text()
    shader = shader[:start] + replacement + shader[stop:]

    shader_binary = overlay / "shaders" / f"{RENDER_SHADER_NAME}.spv"
    shader_source.write_text(shader)
    run([
        "rtk", "proxy", "glslangValidator", f"-I{ROOT / 'shaders'}", "-V",
        str(shader_source), "-o", str(shader_binary),
    ])
    return shader_source


def video_metadata(path: Path) -> dict[str, int | float | str]:
    result = run([
        "rtk", "proxy", "ffprobe", "-v", "error", "-select_streams", "v:0",
        "-show_entries", "stream=codec_name,width,height,r_frame_rate,nb_frames",
        "-show_entries", "format=duration", "-of", "json", str(path),
    ], capture=True)
    payload = json.loads(result.stdout)
    stream = payload["streams"][0]
    numerator, denominator = (int(value) for value in stream["r_frame_rate"].split("/", 1))
    return {
        "codec": stream["codec_name"],
        "width": int(stream["width"]),
        "height": int(stream["height"]),
        "fps": numerator / denominator,
        "frames": int(stream["nb_frames"]),
        "durationSeconds": float(payload["format"]["duration"]),
    }


def working_tree_dirty() -> bool:
    result = run(["rtk", "proxy", "git", "status", "--porcelain=v1"], capture=True)
    return bool(result.stdout.strip())


def require_study_video(path: Path) -> dict[str, int | float | str]:
    metadata = video_metadata(path)
    expected = {
        "codec": "h264",
        "width": WIDTH,
        "height": HEIGHT,
        "fps": float(FPS),
        "frames": FRAME_COUNT,
        "durationSeconds": FRAME_COUNT / FPS,
    }
    if metadata != expected:
        raise RuntimeError(f"unexpected video metadata for {path}: {metadata}")
    return metadata


def run_native(executable: Path, output: Path, name: str, strength: int) -> dict[str, object]:
    path = output / f"{name}.mp4"
    argv = [
        str(executable), "--smoke-scene", "bowed-plumes", "--headless",
        "--capture", "video", "--frames", str(FRAME_COUNT), "--fps", str(FPS),
        "--width", str(WIDTH), "--height", str(HEIGHT), "--grid-width", str(GRID),
        "--grid-height", str(GRID), "--debug-view", "vorticity", "--anti-aliasing", "off",
        "--require-validation", "--smoke-vorticity", str(strength), "--output", str(path),
    ]
    result = run(
        ["rtk", "proxy", *argv],
        env={**os.environ, "CUBEY_SINGLE_PLUME_CAPTURE": "1", "VK_LAYER_VALIDATE_SYNC": "1"},
        capture=True,
    )
    log_text = result.stdout + result.stderr
    (output / f"{name}.log").write_text(log_text)
    device = None
    for line in log_text.splitlines():
        if "headless_video:" in line and " wrote " in line:
            device = line.split("headless_video:", 1)[1].split(" wrote ", 1)[0].strip()
            break
    if device is None:
        raise RuntimeError(f"{name} capture log did not report its Vulkan device")
    return {
        "strength": strength,
        "device": device,
        "path": relative(path),
        "bytes": path.stat().st_size,
        "sha256": sha256(path),
        "video": require_study_video(path),
    }


def render_deliveries(output: Path) -> dict[str, dict[str, object]]:
    curl_native = output / "curl-native.mp4"
    confinement_off = output / "confinement-off-native.mp4"
    curl = output / "smoke-2d-single-plume-curl.mp4"
    confinement = output / "smoke-2d-single-plume-confinement.mp4"
    curl_poster = output / "smoke-2d-single-plume-curl.webp"
    confinement_poster = output / "smoke-2d-single-plume-confinement.webp"

    # These match the original delivery commands recovered from the capture session.
    run([
        "rtk", "proxy", "ffmpeg", "-v", "error", "-y", "-i", str(curl_native),
        "-map", "0:v", "-c", "copy", "-movflags", "+faststart", str(curl),
    ])
    run([
        "rtk", "proxy", "ffmpeg", "-v", "error", "-y",
        "-i", str(confinement_off), "-i", str(curl_native),
        "-filter_complex",
        "[0:v]crop=400:716:0:0[a];[1:v]crop=400:716:0:0[b];[a][b]hstack=inputs=2",
        "-an", "-c:v", "libx264", "-preset", "fast", "-crf", "16",
        "-pix_fmt", "yuv420p", "-movflags", "+faststart", str(confinement),
    ])
    run([
        "rtk", "proxy", "ffmpeg", "-v", "error", "-y", "-ss", "3", "-i", str(curl),
        "-frames:v", "1", "-quality", "91", str(curl_poster),
    ])
    run([
        "rtk", "proxy", "ffmpeg", "-v", "error", "-y", "-ss", "4.5", "-i", str(confinement),
        "-frames:v", "1", "-quality", "91", str(confinement_poster),
    ])

    outputs = {
        "curl": curl,
        "confinement": confinement,
        "curlPoster": curl_poster,
        "confinementPoster": confinement_poster,
    }
    result: dict[str, dict[str, object]] = {}
    for name, path in outputs.items():
        metadata = require_study_video(path) if path.suffix == ".mp4" else None
        if path.suffix == ".webp":
            probe = run([
                "rtk", "proxy", "identify", "-format", "%w %h", str(path),
            ], capture=True)
            if probe.stdout.strip() != f"{WIDTH} {HEIGHT}":
                raise RuntimeError(f"unexpected poster dimensions for {path}: {probe.stdout}")
        result[name] = {
            "path": relative(path),
            "bytes": path.stat().st_size,
            "sha256": sha256(path),
            **({"video": metadata} if metadata is not None else {"width": WIDTH, "height": HEIGHT}),
        }
    return result


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", required=True, type=Path,
                        help="fresh directory for native masters, delivery files and logs")
    args = parser.parse_args()
    output = args.output.resolve()
    dirty_at_start = working_tree_dirty()
    output.mkdir(parents=True, exist_ok=False)

    shader_sources = [
        INJECTORS, RESOURCES, RENDER_SHADER, *NATIVE_SHADER_SOURCES,
    ]
    source_hashes = verify_native_sources_are_at_head(shader_sources)
    revision = native_revision()
    executable = make_overlay(output)
    shader_source = build_vorticity_shader(output)

    masters = {
        "curl": run_native(executable, output, "curl-native", 5),
        "confinementOff": run_native(executable, output, "confinement-off-native", 0),
    }
    deliveries = render_deliveries(output)
    shader_binary = output / "native-overlay/shaders" / f"{RENDER_SHADER_NAME}.spv"
    capture_receipt = {
        "schema": "cubey.smoke-2d.vorticity-capture",
        "version": 1,
        "sourceRevision": revision,
        "workingTreeDirty": dirty_at_start,
        "nativeSourceHashes": source_hashes,
        "capture": {
            "scene": "bowed-plumes",
            "fixture": "single-plume study override in capture_single_plume.make_overlay",
            "sourceOffVideoSeconds": STOP_SECONDS,
            "grid": [GRID, GRID],
            "simulationStepSeconds": 1 / 60,
            "frames": FRAME_COUNT,
            "fps": FPS,
            "renderSize": [WIDTH, HEIGHT],
            "debugView": "vorticity",
            "antiAliasing": "off",
            "syncValidation": True,
            "environment": {
                "CUBEY_SINGLE_PLUME_CAPTURE": "1",
                "VK_LAYER_VALIDATE_SYNC": "1",
                "VK_DRIVER_FILES": os.environ.get("VK_DRIVER_FILES"),
            },
            "device": masters["curl"]["device"],
            "vorticityStrength": {"curl": 5, "confinementOff": 0, "confinementOn": 5},
            "panels": {
                "curl": "left is rendered dye; right reads the native signed curl buffer at scale 5",
                "confinement": "left is the strength-0 run; right is the strength-5 run, with dye cropped from each render",
            },
            "shaderStages": {
                "curl": relative(ROOT / CURL_SHADER),
                "confinement": relative(ROOT / CONFINEMENT_SHADER),
                "render": "the study render shader reads the curl scalar produced before confinement",
            },
        },
        "renderRecipe": {
            "captureScript": relative(Path(__file__)),
            "captureScriptSha256": sha256(Path(__file__)),
            "baseShader": relative(Path(__file__).with_name("single_plume_render.glsl")),
            "baseShaderSha256": sha256(Path(__file__).with_name("single_plume_render.glsl")),
            "vorticityPanel": relative(PANEL_SHADER),
            "vorticityPanelSha256": sha256(PANEL_SHADER),
            "compiledShaderSource": relative(shader_source),
            "compiledShaderSourceSha256": sha256(shader_source),
            "compiledShaderBinarySha256": sha256(shader_binary),
            "executableSha256": sha256(executable),
        },
        "masters": masters,
        "delivery": deliveries,
        "commands": {
            "curl": "ffmpeg -v error -y -i curl-native.mp4 -map 0:v -c copy -movflags +faststart curl.mp4",
            "confinement": "ffmpeg -v error -y -i confinement-off-native.mp4 -i curl-native.mp4 -filter_complex '[0:v]crop=400:716:0:0[a];[1:v]crop=400:716:0:0[b];[a][b]hstack=inputs=2' -an -c:v libx264 -preset fast -crf 16 -pix_fmt yuv420p -movflags +faststart confinement.mp4",
            "curlPoster": "ffmpeg -v error -y -ss 3 -i curl.mp4 -frames:v 1 -quality 91 curl.webp",
            "confinementPoster": "ffmpeg -v error -y -ss 4.5 -i confinement.mp4 -frames:v 1 -quality 91 confinement.webp",
        },
    }
    (output / "capture-provenance.json").write_text(json.dumps(capture_receipt, indent=2) + "\n")


if __name__ == "__main__":
    main()
