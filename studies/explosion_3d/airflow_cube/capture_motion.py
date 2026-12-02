"""Capture the 78-tick two-burst cube shot and its native sparse debug view."""
from pathlib import Path
import argparse
import importlib.util
import json
import re
import runpy
import shutil
import subprocess

REPO = Path(__file__).resolve().parents[3]
HERE = REPO / "outputs/site/explosion-cube-motion-replay-2026-12"
CUBE = HERE.with_name("explosion-cube-2026-12")
MATRIX = HERE.with_name("explosion-matrix-2026-12")
DRIVER = runpy.run_path(str(MATRIX / "capture.py"))
BASE = DRIVER["RUN"]
NATIVE = HERE / "native"
BANK = HERE / "bank"
FIELDS = HERE / "fields"
DEBUG_BENCH = HERE / "sparse-debug-bench"
TICKS = tuple(range(1, 79))


def replace(source, old, new):
    assert source.count(old) == 1, old
    return source.replace(old, new)


def build_debug():
    spec = importlib.util.spec_from_file_location("sparse_builder", MATRIX / "sparse/build.py")
    builder = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(builder)
    base = CUBE / "sparse-native"
    NATIVE.mkdir(exist_ok=True)
    for header in base.glob("*.h"):
        shutil.copy2(header, NATIVE / header.name)

    app = (base / "sparse_pyro_app.cpp").read_text()
    app = replace(app, "if (!matrix_dump_dir_ || tick_ == 0 || (tick_ & 1U) != 0) return;",
                  "if (!matrix_dump_dir_ || tick_ == 0) return;")
    app = replace(app, """            if (tick_ == 30U || tick_ == 56U || tick_ == 78U) {
                std::ofstream air""", """            {
                std::ofstream air""")
    app = replace(app, """{center, orbit_.distance(), render::kAtmosphereEnvironmentSunriseViewYawRadians,
             render::kAtmosphereEnvironmentSunriseViewPitchRadians}""",
                  """{center, orbit_.distance(),
             debug_view_ ? -0.82F : render::kAtmosphereEnvironmentSunriseViewYawRadians,
             debug_view_ ? -0.35F : render::kAtmosphereEnvironmentSunriseViewPitchRadians}""")
    app_object = builder.compile_object(NATIVE, "sparse_pyro_app", app)
    renderer = (base / "sparse_pyro_renderer.cpp").read_text()
    renderer = replace(renderer, "            recorder.draw(24, count, 0, total + first);",
                       """            recorder.draw(24, count, 0, total + first);
        recorder.draw(24, 1, 0, 2U * total);""")
    renderer_object = builder.compile_object(NATIVE, "sparse_pyro_renderer", renderer)
    builder.link(NATIVE, {
        "sparse_pyro_app.cpp.o":app_object, "sparse_pyro_renderer.cpp.o":renderer_object,
        "sparse_pyro_solver.cpp.o":MATRIX / "sparse/p192/native/sparse_pyro_solver.o",
        "pyro_3d_app.cpp.o":MATRIX / "sparse/p192/native/pyro_3d_app.o",
    }, DEBUG_BENCH)

    original = MATRIX / "sparse/p192"
    shutil.copytree(original / "bank", BANK, dirs_exist_ok=True)
    source = (original / "shaders/sparse_bricks_body.glsl").read_text()
    source = replace(source, "    bool material = gl_InstanceIndex >= count;", """    if (gl_InstanceIndex == 2 * count) {
        uint corner = cubeEdges[gl_VertexIndex / 2][gl_VertexIndex % 2];
        vec3 offset = vec3(uvec3(corner, corner >> 1u, corner >> 2u) & 1u);
        vec3 world = (vec3(camera.minKey.xyz) + offset * vec3(camera.poolDimsCount.xyz)) *
                     (8.0 / 192.0);
        gl_Position = project(world);
        lineColor = vec4(0.82, 0.93, 1.0, 0.88);
        return;
    }
    bool material = gl_InstanceIndex >= count;""")
    body = """    float depth = dot(relative, camera.forward.xyz);
    float tanHalfFov = camera.rightTanHalfFov.w;
    gl_Position = vec4(dot(relative, camera.rightTanHalfFov.xyz) / (tanHalfFov * camera.upAspect.w),
                       -dot(relative, camera.upAspect.xyz) / tanHalfFov,
                       depth - 0.025, depth);"""
    source = replace(source, body, "    gl_Position = project(worldOrigin.xyz + offset * (8.0 / 192.0));")
    source = replace(source, "    vec3 relative = worldOrigin.xyz + offset * (8.0 / 192.0) - camera.positionPitch.xyz;\n", "")
    source = replace(source, "void main() {", """vec4 project(vec3 world) {
    vec3 relative = world - camera.positionPitch.xyz;
""" + body.replace("gl_Position =", "return") + """
}

void main() {""")
    shader = HERE / "sparse_bricks_body.glsl"
    shader.write_text(source)
    vertex = HERE / "sparse_bricks_gpu.vert"
    shutil.copyfile(original / "shaders" / vertex.name, vertex)
    builder.compile_shader(vertex, BANK / f"{vertex.name}.spv")


def capture(arm, width=1280, height=720, frames=78, preview=False):
    sparse = arm == "sparse"
    assert sparse or (width == 1280 and height == 720 and not preview)
    binary = DEBUG_BENCH if sparse else CUBE / "dense-bench"
    settings = BASE["SETTINGS"].copy()
    if sparse:
        settings[settings.index("--capture-camera-distance") + 1] = "4.35"
        settings[settings.index("--capture-target-height") + 1] = "1.0"
    folder = HERE / ("preview" if preview else arm)
    folder.mkdir(exist_ok=True)
    output = folder / "capture.mp4"
    args = [str(binary), *settings, *BASE["ARMS"][arm], "--headless", "--capture", "video",
            "--width", str(width), "--height", str(height), "--frames", str(frames),
            "--require-validation", "--print-frame-stats",
            "--debug-view", "sparse-bricks" if sparse else "smoke", "--output", str(output)]
    env = DRIVER["environment"](arm, 192 if sparse else 256)
    for key in ("CUBEY_EXPLOSION_MATRIX_DUMP", "CUBEY_EXPLOSION_REPLAY", "CUBEY_EXPLOSION_DEBUG_FIELDS"):
        env.pop(key, None)
    if sparse:
        env["CUBEY_LIVE_SHADER_DIR"] = str(BANK)
    if not sparse or preview:
        env["VK_LAYER_VALIDATE_SYNC"] = "1"
    else:
        FIELDS.mkdir(exist_ok=True)
        env["CUBEY_EXPLOSION_MATRIX_DUMP"] = str(FIELDS)
    log = folder / "capture.log"
    with log.open("w") as stream:
        subprocess.run(args, env=env, stdout=stream, stderr=subprocess.STDOUT, check=True)
    text = log.read_text()
    assert BASE["GPU"] in text and not re.search(r"VUID-|SYNC-HAZARD|validation error", text, re.I)
    assert f"{width}x{height}, {frames} frames @ 60 fps" in text
    if sparse:
        assert "sparse_explosion_setup fine=384x384x384 shadow=128x128x128" in text
    else:
        assert "flow=256x256x256" in text and "material_grid=384x448x448" in text
        ordinary = json.loads((CUBE / "dense-validated/receipt.json").read_text())
        assert DRIVER["hash_file"](output) == ordinary["video_sha256"]
    if sparse and not preview:
        assert [int(tick) for tick in re.findall(r"explosion_matrix_dump: step=(\d+)", text)] == list(TICKS)
        rows = []
        for tick in TICKS:
            stem = FIELDS / f"frame-{tick:03}"
            keys = stem.with_suffix(".keys")
            payload = stem.with_suffix(".rgba16f")
            air = stem.with_suffix(".air-keys")
            air_bytes = air.stat().st_size
            key_bytes = keys.stat().st_size
            assert key_bytes % 12 == 0 and air_bytes % 12 == 0
            assert payload.stat().st_size == key_bytes // 12 * 4096
            if tick % 2 == 0:
                for item in (keys, payload):
                    assert DRIVER["hash_file"](item) == DRIVER["hash_file"](CUBE / "fields" / item.name)
            rows.append({"tick":tick, "air_tiles":air_bytes//12, "material_tiles":key_bytes//12})
        (HERE / "tiles.json").write_text(json.dumps(rows, indent=2) + "\n")
    print(arm, "preview" if preview else "motion", "validated", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("build", "preview", "dense", "sparse"))
    action = parser.parse_args().action
    HERE.mkdir(parents=True, exist_ok=True)
    if action == "build":
        build_debug()
    elif action == "preview":
        capture("sparse", frames=18, preview=True)
    else:
        capture(action)
