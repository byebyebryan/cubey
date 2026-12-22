"""Changing the sky should alter the final image and leave the fluid fields alone."""

from pathlib import Path
import subprocess
import sys
import tempfile


def render(app, view, *options):
    with tempfile.TemporaryDirectory() as tmp:
        output = Path(tmp) / "frame.png"
        result = subprocess.run(
            [app, "--headless", "--frames", "8", "--width", "192", "--height", "108",
             "--grid-width", "32", "--grid-height", "64", "--grid-depth", "32",
             "--pyro-tall-domain", "--pyro-coarse-flow", "--pyro-ray-skipping",
             "--time-of-day-mode", "solar", "--time-hours", "18",
             "--time-speed-hours-per-second", "0", "--debug-view", view,
             "--output", str(output), *options],
            capture_output=True, text=True, timeout=60)
        log = result.stdout + result.stderr
        if result.returncode and any(reason in log for reason in (
            "no Vulkan physical devices found", "vkEnumeratePhysicalDevices",
            "no Vulkan device with required queues and dynamic rendering found",
        )):
            print(log)
            sys.exit(77)
        if result.returncode or "vulkan validation error" in log:
            raise RuntimeError(log)
        return output.read_bytes()


for executable in sys.argv[1:]:
    for field in ("smoke", "density-slice", "velocity"):
        scene = render(executable, field)
        original = render(executable, field, "--pyro-plain-sky")
        if field == "smoke" and scene == original:
            raise AssertionError(f"{executable}: Plain sky did not change the final image")
        if field != "smoke" and scene != original:
            raise AssertionError(f"{executable}: Plain sky changed the {field} view")
