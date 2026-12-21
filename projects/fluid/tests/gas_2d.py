"""GPU reference cases for the open 2D grid. No image analysis dependencies."""

from array import array
from math import exp, isfinite
from pathlib import Path
import subprocess
import sys
import tempfile

NX, NY = 512, 256
PITCH = NX + 1
FIRE, PULSE = sys.argv[1:]


def run(app, start, end, *options):
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        result = subprocess.run(
            [app, "--headless", "--width", "320", "--height", "180",
             "--frames", str(end), "--output", str(folder / "frame.png"),
             "--dump-dir", tmp, "--dump-first", str(start), "--dump-last", str(end),
             *options], capture_output=True, text=True, timeout=170)
        log = result.stderr + result.stdout
        if result.returncode and any(s in log for s in (
            "no Vulkan physical devices found", "vkEnumeratePhysicalDevices",
            "no Vulkan device with required queues and dynamic rendering found",
        )):
            print(log)
            sys.exit(77)
        if result.returncode or "vulkan validation error" in log:
            raise RuntimeError(log)
        states = []
        for tick in range(start, end + 1):
            a = array("f", (folder / f"grid-{tick}.f32").read_bytes())
            assert len(a) == (NY + 1) * PITCH * 8 and all(map(isfinite, a))
            states.append(tuple(a[i::8] for i in range(8)))
        return states


def check_projection(state):
    # Compare net inflow/outflow using the actual lower-face storage. Sum
    # exterior faces independently so a missing open edge cannot cancel.
    u, v, target = state[4:7]
    total = sum(target)
    err = 0.0
    for y in range(1, NY):
        for i in range(PITCH * y + 1, PITCH * y + NX):
            div = u[i + 1] - u[i] + v[i + PITCH] - v[i]
            err = max(err, abs(div - target[i]))
    flux = sum(u[y*PITCH+NX] - u[y*PITCH+1] for y in range(1, NY))
    flux += sum(v[NY*PITCH+x] - v[PITCH+x] for x in range(1, NX))
    print(f"requested={total:.7f} boundary={flux:.7f} max residual={err:.3g}")
    assert err < 0.00002 and abs(flux - total) < 0.005


def reaction():
    cold, = run(FIRE, 1, 1, "--no-ignite")
    empty, = run(FIRE, 1, 1, "--no-feed")
    hot, = run(FIRE, 1, 1)
    assert max(cold[1]) > 0 and max(cold[0]) == max(cold[3]) == 0
    assert max(empty[0]) > 0 and max(empty[1]) == max(empty[3]) == 0
    # At tick 1 there is no advected fuel. All newly added fuel is accounted
    # for by the unspent amount and this step's consumption.
    i = 27 * PITCH + 227
    assert hot[0][i] > empty[0][i] and hot[3][i] > 0
    assert abs(hot[3][i] - 0.092 * cold[1][i]) < 1e-6
    assert max(abs(a - b - c) for a, b, c in zip(cold[1], hot[1], hot[3])) < 1e-6
    cutoff, after = run(FIRE, 200, 201)
    fed, continuous = run(FIRE, 200, 201, "--cutoff", "0")
    assert fed == cutoff and sum(continuous[1]) > sum(after[1])
    late, = run(FIRE, 240, 240)
    assert max(cutoff[3]) > 0.1 and max(late[3]) < 0.03 and max(late[0]) > 0.2
    assert sum(late[1]) < 0.15 * sum(cutoff[1])
    check_projection(after)


def comparison():
    on, = run(PULSE, 1, 1, "--comparison")
    off, = run(PULSE, 1, 1, "--comparison", "--no-expansion")
    assert on[:4] == off[:4] and max(off[6]) == 0
    assert min(on[5]) < -0.2 and max(on[4]) > 0.2
    for state in (on, off):
        check_projection(state)
    last, released = run(PULSE, 20, 21, "--comparison")
    assert min(last[5]) < -1 and max(last[4]) > 1
    assert max(abs(0.155 * s - t) for s, t in zip(last[2], last[6])) < 1e-6
    assert max(released[6]) == 0 and max(released[5]) > 0.1
    check_projection(last)
    check_projection(released)
    replay, = run(PULSE, 21, 21, "--comparison", "--debug-view", "velocity")
    assert replay == released
    return on


def rolling_cap(reference):
    first, = run(PULSE, 1, 1)
    off, = run(PULSE, 1, 1, "--no-expansion")
    assert first[:4] == off[:4] == reference[:4] and max(off[6]) == 0
    check_projection(off)
    # The film keeps expanding across the comparison's abrupt release.
    before, after = run(PULSE, 20, 21)
    last, done = run(PULSE, 48, 49)
    for tick, state in [(1, first), (20, before), (21, after), (48, last), (49, done)]:
        x = min(1, max(0, (tick - 32) / 17))
        rate = 0.214 * exp(-0.064 * (tick - 1)) * (1 - x*x*(3 - 2*x))
        assert max(abs(rate * z - target) for z, target in zip(state[2], state[6])) < 1e-6
        check_projection(state)
    assert max(after[6]) > max(last[6]) > max(done[6]) == 0
    assert max(done[5]) > 0.1
    replay, = run(PULSE, 21, 21, "--debug-view", "velocity")
    assert replay == after


reaction()
rolling_cap(comparison())
