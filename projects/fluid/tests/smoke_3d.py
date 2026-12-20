"""Check the two dyes and signed six-neighbor projection on the native GPU."""
from math import isfinite
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

NX, NY, NZ = 144, 96, 84
PLANE = NX * NY
TICK = 118


def run(*options):
    with tempfile.TemporaryDirectory() as tmp:
        out = Path(tmp)
        result = subprocess.run(
            [sys.argv[1], "--headless", "--width", "384", "--height", "216",
             "--grid-width", str(NX), "--output", str(out / "frame.png"),
             "--dump-dir", tmp, "--dump-first", str(TICK), "--dump-last", str(TICK),
             *options], capture_output=True, text=True, timeout=170)
        log = result.stdout + result.stderr
        if result.returncode and any(s in log for s in (
            "no Vulkan physical devices found", "vkEnumeratePhysicalDevices",
            "no Vulkan device with required queues and dynamic rendering found",
            "Smoke 3D requires extended storage formats", "Smoke 3D needs filtered",
        )):
            print(log)
            sys.exit(77)
        if result.returncode or "vulkan validation error" in log or f"gas final tick {TICK}\n" not in log:
            raise RuntimeError(log)
        fields = {}
        for name in ("velocity", "tentative", "dye", "light"):
            fields[name] = (out / f"{name}-{TICK}.f16").read_bytes()
            stride = 8 if name in ("velocity", "tentative") else 4
            assert len(fields[name]) == PLANE * NZ * stride
        return (out / "frame.png").read_bytes(), fields


def residual(field, i):
    # The projection's positive faces belong to i and negative faces to
    # its three lower neighbors. These are half-precision cells per step.
    vx, vy, vz = struct.unpack_from("<3e", field, i * 8)
    return (vx - struct.unpack_from("<e", field, (i - 1) * 8)[0] +
            vy - struct.unpack_from("<e", field, (i - NX) * 8 + 2)[0] +
            vz - struct.unpack_from("<e", field, (i - PLANE) * 8 + 4)[0])


def check(fields):
    colored = [0, 0]
    lit = [0, 0]
    before = after = 0.0
    for i, (a, b) in enumerate(struct.iter_unpack("<2e", fields["dye"])):
        assert 0 <= a <= 1 and 0 <= b <= 1
        if a + b < 0.01:
            continue
        key, rim = struct.unpack_from("<2e", fields["light"], i * 4)
        assert min(key, rim) >= 0 and isfinite(key + rim)
        if max(a, b) > 5 * min(a, b):
            channel = int(b > a)
            colored[channel] += 1
            lit[channel] += key > 0 and rim > 0
        if i % NX and (i // NX) % NY and i >= PLANE:
            before += residual(fields["tentative"], i) ** 2
            after += residual(fields["velocity"], i) ** 2
    print(f"Amber/cyan cells {colored}, both light paths {lit}, squared imbalance {before:.4f} -> {after:.4f}")
    assert min(colored) > 500 and min(lit) > 500
    assert 0 < after < 0.3 * before


front, baseline = run("--frames", str(TICK))
check(baseline)
stop = ("--pre-roll", str(TICK), "--freeze", "--frames", "3")
paused, held = run(*stop)
side, turned = run(*stop, "--yaw", "100")
assert baseline == held == turned and front == paused and front != side
del held, turned
amber, single = run(*stop, "--debug-view", "amber")
assert baseline == single
cyan, other = run(*stop, "--debug-view", "cyan")
assert baseline == other and len({front, amber, cyan}) == 3
