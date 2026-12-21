"""Verify native recordings, extract the teaching samples and stage the site files.

Requires Python 3.11+, ffprobe and ffmpeg (libx264, libwebp). The output
directory must be new. Add --import-media to install a validated candidate.
"""
import argparse
from fractions import Fraction
from hashlib import sha256
import json
from pathlib import Path
import runpy
import subprocess

from gas_evidence import measure, require

TOOLS = Path(__file__).resolve().parent
SITE = TOOLS.parent
RECEIPT = "site/media/receipts/gas-scenes.json"
PREVIEWS = runpy.run_path(str(TOOLS / "prepare-hover-previews.py"))
SHA = PREVIEWS["sha"]


def save(path, data):
    path.write_text(json.dumps(data, indent=2, ensure_ascii=path.name != "manifest.json") + "\n")
    return path


def verify_native(src, report):
    for rec in report["recordings"].values():
        require(SHA(src / rec["output"]) == rec["sha256"], "Recording identity changed")
        for name, digest in rec.get("rawFields", {}).items():
            require(SHA(src / Path(rec["output"]).stem / name) == digest, f"Field changed in {rec['output']}")
    for key in ("flame", "heat", "burn", "fuel", "bloom", "lift", "pulse", "plumes", "orbit", "layers"):
        rec = report["recordings"][key]
        options = rec["arguments"]
        stream = probe(src / rec["output"])
        for name, value in (("--frames", "nb_frames"), ("--width", "width"), ("--height", "height"),
                            ("--fps", "avg_frame_rate")):
            require(Fraction(stream[value]) == int(options[options.index(name) + 1]),
                    f"{key} does not match {name}")
        require(float(stream["start_time"]) == 0, "Recordings must start at zero")


def probe(path):
    streams = json.loads(subprocess.check_output([
        "ffprobe", "-v", "error", "-show_streams", "-of", "json", path]))["streams"]
    require(len(streams) == 1 and streams[0]["codec_type"] == "video", f"Unexpected streams in {path}")
    return streams[0]


def encode(inputs, args, target):
    cmd = ["ffmpeg", "-v", "error", "-nostdin", "-n"]
    for path in inputs:
        cmd += ["-i", str(path)]
    subprocess.run([*cmd, *args, str(target)], check=True)


def prepare(src, out, install):
    out.mkdir(exist_ok=False, parents=True)
    report = json.loads((src / "native.json").read_text())
    verify_native(src, report)
    records = report["recordings"]
    report["delivery"] = {}
    report["ffmpeg"] = subprocess.check_output(["ffmpeg", "-version"], text=True).splitlines()[0]
    report["source"]["note"] = ("The project digest identifies the native sources at recording time. "
                                "The base revision alone does not include these changes.")
    media = json.loads(PREVIEWS["MANIFEST"].read_text())
    assets = {a["id"]: a for a in media["assets"]}
    outputs = {}
    entries = []

    def add(identifier, target, caption, sources, args):
        stream = probe(target)
        video = target.suffix == ".mp4"
        size = target.stat().st_size
        require(size < (8_000_000 if video else 250_000), f"Oversize asset {target}")
        if video:
            require(stream["codec_name"] == "h264" and stream["pix_fmt"] == "yuv420p" and
                    PREVIEWS["fast_start"](target), f"Invalid web film {target}")
        digests = [SHA(p) for p in sources]
        source = digests[0] if len(digests) == 1 else sha256("".join(digests).encode()).hexdigest()
        key = report["source"]["projectSha256"]
        asset = {
            "id": identifier, "file": "/media/" + target.name, "kind": "video" if video else "image",
            "width": stream["width"], "height": stream["height"], "sha256": SHA(target),
            "bytes": size, "caption": caption, "credit": assets["smoke-2d-bowed-plumes"]["credit"],
            "provenance": {
                "source": " + ".join(p.name for p in sources), "sourceSha256": source,
                "sourceRevision": "sha256:" + key, "recipe": RECEIPT,
                "note": ("Native frame or film. The source revision is a project digest."
                         if len(sources) == 1 else
                         "Synchronized crops. Hash of concatenated source digest strings in screen order."),
            },
        }
        report["delivery"][identifier] = {
            "inputs": [p.name for p in sources], "arguments": args, "sha256": asset["sha256"],
            "file": target.name, "bytes": size,
            **({"frames": int(stream["nb_frames"]), "fps": stream["avg_frame_rate"]} if video else {}),
        }
        assets[identifier] = asset
        outputs[identifier] = target

    def poster(identifier, film, index, caption, width):
        target = out / (identifier + ".webp")
        args = ["-vf", f"select=eq(n\\,{index}),scale={width}:-2:flags=lanczos",
                "-frames:v", "1", "-c:v", "libwebp", "-quality", "86"]
        encode([film], args, target)
        add(identifier, target, caption, [film], args)
        report["delivery"][identifier]["frame"] = index

    def film(identifier, names, index, caption, *, crop=None, entry=None):
        paths = [src / records[n]["output"] for n in names]
        target = out / (identifier + "-film.mp4")
        args = ["-an"]
        # Preserve every native step. The smoke approach is presented at
        # 24 fps so the first contact and turn have a little longer to read.
        if entry:
            fps = "24" if entry == "smoke-3d" else "30"
            args += ["-vf", f"scale=1280:720:flags=lanczos,settb=1/{fps},setpts=N", "-r", fps,
                     "-fps_mode", "cfr", "-c:v", "libx264", "-preset", "slow",
                     "-crf", "16", "-pix_fmt", "yuv420p", "-g", "30"]
        elif crop:
            parts = [f"[{i}:v]crop={crop}[p{i}]" for i in range(len(paths))]
            stack = "".join(f"[p{i}]" for i in range(len(paths))) + f"hstack=inputs={len(paths)}"
            args += ["-filter_complex", ";".join([*parts, stack]),
                     "-c:v", "libx264", "-preset", "slow", "-crf", "16", "-pix_fmt", "yuv420p", "-g", "12"]
        else:
            args += ["-c:v", "copy"]
        args += ["-movflags", "+faststart"]
        encode(paths, args, target)
        add(identifier + "-film", target, caption, paths, args)
        info = report["delivery"][identifier + "-film"]
        for path in paths:
            native = probe(path)
            expected = "24/1" if entry == "smoke-3d" else native["avg_frame_rate"]
            require(info["frames"] == int(native["nb_frames"]) and info["fps"] == expected,
                    f"Delivery changed the timeline of {path}")
        poster(identifier, target, index, caption, min(1280, assets[identifier + "-film"]["width"]))
        if entry:
            entries.append(entry)
            media["selections"].setdefault(entry, {}).update(poster=identifier, film=identifier + "-film")

    film("fire-2d-last-flame", ["flame"], 67,
         "A crossdraft bends the flame. The last curl lifts away when the fuel stops.", entry="fire-2d")
    film("explosion-2d-first-bloom", ["bloom"], 20,
         "The flash fades as dark smoke curls over the top of the rising cloud.", entry="explosion-2d")
    film("smoke-3d-bowed-plumes", ["plumes"], 90,
         "Two plumes approach at different depths and curl around each other.", entry="smoke-3d")
    film("fire-2d-fields", ["fuel", "heat", "burn"], 0,
         "Fuel left, temperature and fuel consumed during one step, shown in sync.", crop="528:720:404:0")
    film("explosion-2d-fields", ["lift", "pulse"], 0,
         "The same warm patch with lift alone and with a short expansion.", crop="608:640:336:50")
    film("smoke-3d-orbit", ["orbit"], 0, "A full turn around the frozen fold at step 118.")
    film("smoke-3d-layers", ["layers"], 0, "A camera-facing slice moves deeper into the same fold.")
    report["samples"] = measure(src, records, out)
    for step in report["samples"]["faces"]["steps"]:
        tick = step["tick"]
        poster(f"smoke-3d-step-{tick}", outputs["smoke-3d-bowed-plumes-film"], tick - 28,
               f"The Bowed Plumes volume at simulation step {tick}.", 400)

    media["assets"] = list(assets.values())
    candidate, previews, clips = PREVIEWS["prepare"](media, out, entries, outputs)
    # Keep the pre-existing catalog order so a new capture does not rewrite
    # unrelated media records in the review diff.
    ordered = {a["id"]: a for a in media["assets"]}
    ordered.update((a["id"], a) for a in candidate["assets"])
    candidate["assets"] = list(ordered.values())
    receipt = save(out / "gas-scenes.json", report)
    save(out / "manifest.json", candidate)
    save(out / "hover-previews.json", previews)
    if install:
        PREVIEWS["commit"](candidate, previews, {**outputs, **clips}, [(receipt, SITE.parent / RECEIPT)])
    print(f"Validated {len(outputs)} assets and {len(clips)} previews in {out}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path)
    parser.add_argument("out", type=Path)
    parser.add_argument("--import-media", action="store_true")
    args = parser.parse_args()
    prepare(args.capture.resolve(), args.out.resolve(), args.import_media)
