"""Extract the scene inspections from the exact frames used by the films.

Raw images are contiguous, x fastest. Source locations differ between the
2D and 3D operators. Keep their divergence sums separate.
"""
from array import array
from itertools import product
from math import cos, floor, hypot, prod, radians, sin
from struct import unpack
import subprocess
import sys


def require(ok, message):
    if not ok:
        raise ValueError(message)


def sample(file, point, width, channels):
    x, y, z = point
    height = width * 2 // 3
    require(0 <= x < width and 0 <= y < height and 0 <= z < width * 7 // 12, "Sample outside grid")
    file.seek(2 * channels * (x + width * (y + height * z)))
    return unpack(f"<{channels}e", file.read(2 * channels))


def camera(tick, width):
    """Axes and ortho scale from smoke_3d.frag at yaw 10, pitch 6."""
    yaw, pitch = radians(10), radians(6)
    right = (cos(yaw), 0, -sin(yaw))
    up = (-sin(yaw) * sin(pitch), cos(pitch), -cos(yaw) * sin(pitch))
    eye = (sin(yaw) * cos(pitch), sin(pitch), cos(yaw) * cos(pitch))
    s = min(1, max(0, (tick / 30 - 3.36) / (6.07 - 3.36)))
    scale = width * (0.822 + 0.356 * s * s * (3 - 2 * s))
    return right, up, eye, scale


def six_faces(folder, point, width, tick):
    # divergence.comp reads the positive components at p and subtracts the
    # corresponding component at p - axis. Positive here always means out.
    def faces(name):
        with (folder / f"{name}-{tick}.f16").open("rb") as file:
            pos = sample(file, point, width, 4)
            values = []
            for i in range(3):
                neighbor = list(point)
                neighbor[i] -= 1
                neg = sample(file, neighbor, width, 4)
                values.extend((-neg[i], pos[i]))
            return values

    before, after = faces("tentative"), faces("velocity")
    side, depth = sum(after[:4]), sum(after[4:])
    require(side > 0 > depth and abs(sum(after)) < min(abs(sum(before)), side * 0.28),
            f"Recheck the six-face example at tick {tick}")
    if tick in (118, 128):
        require(min(after[:4]) > 0 > max(after[4:]), "Opening no longer has four outward arrows")
    right, up, _, scale = camera(tick, width)
    pos = [v + 0.5 - n / 2 for v, n in zip(point, (width, width * 2 // 3, width * 7 // 12))]

    def dot(axis):
        return sum(v * e for v, e in zip(pos, axis))

    with (folder / f"dye-{tick}.f16").open("rb") as file:
        dye = sample(file, point, width, 2)
    if tick in (118, 128):
        require(sum(dye) > 0.025, "Selected example should be in a plume")
    return {"tick": tick, "before": before, "after": after, "dye": dye,
            "screen": [0.5 + dot(right) / scale, 0.5 - dot(up) / (scale * 9 / 16)]}


def sightline(folder, delivery, x=407, y=375):
    right, up, eye, scale = camera(118, 384)
    dx = (x + 0.5 - 640) / 1280
    dy = (360 - y - 0.5) / 1280
    center = [v + (r * dx + u * dy) * scale for v, r, u in zip((191.5, 127.5, 111.5), right, up)]
    samples = []
    with (folder / "plumes/dye-118.f16").open("rb") as file:
        for frame in range(57):
            depth = 8 - 0.5 * frame
            pos = [v + depth * e for v, e in zip(center, eye)]
            pair = [0.0, 0.0]
            for d in product((0, 1), repeat=3):
                index = [floor(v) + shift for v, shift in zip(pos, d)]
                weight = prod(1.0 - abs(i - v) for i, v in zip(index, pos))
                for channel, value in enumerate(sample(file, index, 384, 2)):
                    pair[channel] += weight * value
            samples.append([round(v, 7) for v in pair])

    def pixel(name, count):
        rgb = subprocess.check_output([
            "ffmpeg", "-v", "error", "-i", delivery / name, "-vf",
            f"format=rgb24,crop=1:1:{x}:{y}:exact=1", "-f", "rawvideo", "-"])
        require(len(rgb) == count * 3, f"Unexpected frame count in {name}")
        return [list(rgb[i:i + 3]) for i in range(0, len(rgb), 3)]

    shaded, layers = pixel("smoke-3d-bowed-plumes-film.mp4", 162)[90], pixel("smoke-3d-layers-film.mp4", 57)
    require(shaded[2] - shaded[0] > 40 and layers[0][2] - layers[0][0] > 40 and
            layers[-1][0] - layers[-1][2] > 40, "Check the decoded near and far colors")
    require(samples[0][1] > 5 * samples[0][0] and samples[-1][0] > 5 * samples[-1][1],
            "Dye concentrations disagree with the two ends of the film")
    return {"pixel": [x, y], "size": [1280, 720], "tick": 118, "shadedRGB": shaded,
            "nearRGB": layers[0], "farRGB": layers[-1], "firstDepth": 8, "step": -0.5,
            "amberCyan": samples}


def read_grid(folder, name, tick):
    grid = array("f", (folder / name / f"grid-{tick}.f32").read_bytes())
    if sys.byteorder != "little":
        grid.byteswap()
    require(len(grid) == 1025 * 513 * 8, "Wrong grid capture resolution")
    return [grid[i::8] for i in range(8)]


def balance(fields):
    u, v, target = fields[4:7]
    nx, ny, pitch = 1024, 512, 1025
    error = max(abs(u[i+1] - u[i] + v[i+pitch] - v[i] - target[i])
                for y in range(1, ny) for i in range(y*pitch + 1, y*pitch + nx))
    flux = sum(u[y*pitch+nx] - u[y*pitch+1] for y in range(1, ny))
    flux += sum(v[ny*pitch+x] - v[pitch+x] for x in range(1, nx))
    requested = sum(target)
    require(error < 0.00002 and abs(flux - requested) < 0.01, "Wrong expansion target or flux")
    return {"requested": requested, "boundary": flux, "maxError": error, "minV": min(v), "maxV": max(v)}


def plume_motion(fields):
    """Measure spreading relative to the moving tracer centroid, in grid units."""
    tracer, u, v = fields[2], fields[4], fields[5]
    pitch = 1025
    cells = [(i, z) for i, z in enumerate(tracer) if z > 0.0001]
    mass = sum(z for _, z in cells)
    require(mass > 0, "Missing smoke in the rolling cap")
    cx = sum((i % pitch) * z for i, z in cells) / mass
    cy = sum((i // pitch) * z for i, z in cells) / mass
    radius = outward = 0.0
    for i, z in cells:
        dx, dy = i % pitch - cx, i // pitch - cy
        r = hypot(dx, dy)
        # Average the two opposing face velocities to get the center velocity.
        vx, vy = (u[i] + u[i+1]) / 2, (v[i] + v[i+pitch]) / 2
        radius += z * r
        if r:
            outward += z * (dx * vx + dy * vy) / r
    return {**balance(fields), "meanRadiusCells": radius / mass, "outwardCellsPerTick": outward / mass}


def measure(folder, records, delivery):
    for key in ("heat", "burn"):
        require(records[key]["rawFields"] == records["fuel"]["rawFields"], "Unmatched burner runs")
    for key in ("layers", "orbit"):
        for name in ("velocity", "tentative", "dye", "light"):
            field = f"{name}-118.f16"
            require(records[key]["rawFields"][field] == records["plumes"]["rawFields"][field],
                    f"{key} does not hold the recorded state")
    steady, late = read_grid(folder, "flame", 200), read_grid(folder, "heat", 240)
    require(max(steady[3]) > .1 and max(late[3]) < .03 and max(late[0]) > .2,
            "Recheck the flame cutoff")
    on, off = read_grid(folder, "pulse", 1), read_grid(folder, "lift", 1)
    require(on[:4] == off[:4] and max(off[6]) == 0 and max(on[6]) > 0,
            "Pulse comparison needs identical initial material and distinct targets")
    last, released = balance(read_grid(folder, "pulse", 20)), balance(read_grid(folder, "pulse", 21))
    require(last["requested"] > 0 and released["requested"] == 0, "Wrong pulse cutoff")
    cap = {f"tick{tick}": plume_motion(read_grid(folder, "bloom", tick)) for tick in (20, 21, 36)}
    speed = cap["tick20"]["outwardCellsPerTick"]
    require(speed > 0 and 0.9 * speed < cap["tick21"]["outwardCellsPerTick"] < speed
            and cap["tick36"]["meanRadiusCells"] > cap["tick21"]["meanRadiusCells"] + 5,
            "The rolling cap should keep spreading as the flash fades")
    center = [198, 149, 111]
    control = [123, 75, 34]
    steps = [six_faces(folder / "plumes", center, 384, tick) for tick in range(114, 123)]
    require(steps[0]["after"][0] < 0 < steps[4]["after"][0] and steps[-1]["after"][2] < 0,
            "Recheck which faces reverse in the lesson")
    return {
        "burner": {"matchedTick": 240, "peakBurn200": max(steady[3]),
                   "peakBurn240": max(late[3]), "peakHeat240": max(late[0])},
        "expansion": {"initialMaterialIdentical": True, "lift": balance(off), "pulse": balance(on),
                      "tick20": last, "tick21": released},
        "rollingCap": cap,
        "ray": sightline(folder, delivery),
        "faces": {"point": center, "grid": [384, 256, 224], "steps": steps,
                  "order": ["left", "right", "bottom", "top", "back", "front"],
                  "units": "cell volumes per tick, positive out",
                  "control": {"point": control, "grid": [240, 160, 140],
                              **six_faces(folder / "control", control, 240, 128)}},
    }
