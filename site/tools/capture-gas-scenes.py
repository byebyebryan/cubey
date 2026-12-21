"""Record the three gas demos and their aligned controls in an empty directory.

Run the release apps, never the independent layout sketches. Field dumps are
local intermediates. See prepare-gas-media.py for the much smaller web bundle.
"""
import argparse
from hashlib import file_digest, sha256
import json
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[2]
FLUID = ROOT / "projects/fluid"


def digest(path):
    with Path(path).open("rb") as handle:
        return file_digest(handle, "sha256").hexdigest()


def source_identity():
    inputs = [FLUID / "CMakeLists.txt", FLUID / "sim/common/dense_volume.h"]
    for subdir in ("fire_2d", "explosion_2d", "smoke_3d", "sim/gas", "sim/gas_2d", "sim/smoke_3d"):
        inputs.extend(p for p in (FLUID / subdir).rglob("*")
                      if p.suffix in {".cpp", ".h", ".vert", ".frag", ".comp", ".glsl"} or p.name == "CMakeLists.txt")
    files = {p.relative_to(ROOT).as_posix(): digest(p) for p in sorted(inputs)}
    key = sha256(json.dumps(files, sort_keys=True, separators=(",", ":")).encode()).hexdigest()
    return {"projectFiles": files, "projectSha256": key,
            "baseRevision": subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()}


def capture(build, out):
    out.mkdir(parents=True, exist_ok=False)
    source = source_identity()
    records = {}
    for app in ("fire_2d", "explosion_2d", "smoke_3d"):
        directory = build / "projects/fluid" / app / "shaders"
        shaders = {p.name: digest(p) for p in sorted(directory.glob("*.spv"))}
        if not shaders:
            raise RuntimeError(f"Missing shader build for {app}")
        source.setdefault("compiledShaders", {})[app] = shaders

    def record(key, app, steps, *, first=1, fps=30, width=1280, extra=(), dump=None, still=False):
        exe = build / "projects/fluid" / app / app
        movie = [] if still else ["--capture", "video", "--fps", str(fps)]
        name = key + (".png" if still else ".mp4")
        inputs = []
        if dump:
            inputs = ["--dump-dir", key, "--dump-first", str(dump[0]), "--dump-last", str(dump[1])]
        options = ["--headless", "--require-validation", "--width", str(width), "--height", str(width * 9 // 16),
                   *movie, "--frames", str(steps), "--pre-roll", str(first - 1), *extra, *inputs, "--output", name]
        print("Recording", name, flush=True)
        run = subprocess.run([exe, *options], cwd=out, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        (out / (key + ".log")).write_text(run.stdout)
        end = first - 1 if "--freeze" in options else first + steps - 1
        if run.returncode or "vulkan validation" in run.stdout.lower() or f"gas final tick {end}\n" not in run.stdout:
            raise RuntimeError(run.stdout)
        device = re.search(r"device=(.+), tick rate=", run.stdout).group(1)
        records[key] = {"app": app, "binarySha256": digest(exe), "device": device, "arguments": options,
                        "output": name, "sha256": digest(out / name), "lastTick": end,
                        "antiAliasing": re.search(r"anti_aliasing: (.+)", run.stdout).group(1)}
        if dump:
            records[key]["rawFields"] = {p.name: digest(p) for p in sorted((out / key).glob("*.f*"))}
        (out / "native.json").write_text(json.dumps({"source": source, "recordings": records}, indent=2) + "\n")

    grid = ["--grid-height", "512"]
    burner = [*grid, "--draft", "1.25", "--cutoff", "200"]
    record("flame", "fire_2d", 189, first=66, width=1920, extra=burner, dump=(200, 201))
    for view in ("heat", "burn", "fuel"):
        record(view, "fire_2d", 91, first=165, width=1280, fps=15,
               extra=[*burner, "--debug-view", view], dump=(240, 240))
    # The film eases out of the flash. Only the controlled pair switches
    # expansion off at step 21. Record that transition from both profiles.
    record("bloom", "explosion_2d", 156, width=1920, extra=grid, dump=(20, 36))
    for key, expansion in [("lift", ["--no-expansion"]), ("pulse", [])]:
        record(key, "explosion_2d", 64, fps=10,
               extra=[*grid, "--comparison", "--debug-view", "velocity", *expansion], dump=(1, 21))
    volume = ["--grid-width", "384", "--yaw", "10", "--pitch", "6", "--depth-offset", "-0.033"]
    record("plumes", "smoke_3d", 162, first=28, width=1920, extra=volume, dump=(114, 122))
    record("orbit", "smoke_3d", 121, first=119, width=1024, fps=24,
           extra=[*volume, "--freeze", "--orbit", "360"], dump=(118, 118))
    record("layers", "smoke_3d", 57, first=119, width=1280, fps=12,
           extra=[*volume, "--freeze", "--debug-view", "layer", "--layer-depth", "8", "--sweep", "-28"],
           dump=(118, 118))
    record("control", "smoke_3d", 128, still=True, dump=(128, 128),
           extra=["--grid-width", "240", "--depth-offset", "0", "--twist", "0"])
    for start, offset in (("offset", "-0.033"), ("flat", "0")):
        for pose, yaw in (("front", "10"), ("side", "100")):
            record(start + "-" + pose, "smoke_3d", 1, first=119, still=True,
                   extra=["--freeze", "--grid-width", "384", "--yaw", yaw, "--pitch", "6",
                          "--depth-offset", offset])
    if source_identity()["projectSha256"] != source["projectSha256"]:
        raise RuntimeError("The recording inputs changed during capture")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=Path)
    parser.add_argument("--build", type=Path, default=ROOT / "build/release")
    args = parser.parse_args()
    capture(args.build.resolve(), args.out.resolve())
