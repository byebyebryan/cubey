"""Render all 78 sparse fields with dense optics, then export the three motion clips."""
import argparse
import json
import re
import subprocess

import numpy as np
from PIL import Image, ImageDraw, ImageFont

from capture_motion import HERE, CUBE, MATRIX, DRIVER, FIELDS, TICKS

REPLAY = HERE / "replay"
EXPORT = HERE / "export"
MEDIA = EXPORT / "media"
HUD = HERE / "hud"
WIDTH, HEIGHT = 1280, 720
FPS = 30
FF = ["ffmpeg", "-v", "error", "-y"]


def prepare():
    REPLAY.mkdir(exist_ok=True)
    low = np.array([-168, 0, -168])
    high = np.array([168, 336, 168])
    rows = []
    for tick in TICKS:
        stem = FIELDS / f"frame-{tick:03}"
        keys = np.fromfile(stem.with_suffix(".keys"), dtype="<i4").reshape(-1, 3)
        assert ((keys >= [-24, 0, -24]) & (keys < [24, 48, 24])).all()
        payload = stem.with_suffix(".rgba16f")
        tiles = np.memmap(payload, mode="r", dtype="<f2", shape=(len(keys), 8, 8, 8, 4))
        origins = keys * 8
        inside = ((origins >= low) & (origins + 8 <= high)).all(axis=1)
        x, y, z = ((origins[inside] - low)//8).T
        field = np.memmap(REPLAY / f"frame-{tick:04}.rgba16f", mode="w+", dtype="<f2", shape=(336,336,336,4))
        blocks = field.reshape(42,8,42,8,42,8,4).transpose(0,2,4,1,3,5,6)
        blocks[z,y,x] = tiles[inside]
        field.flush()
        del blocks, field
        soot = tiles[...,0].sum(axis=(1,2,3), dtype=np.float64)
        total = soot.sum()
        fraction = float(soot[~inside].sum()/total) if total else 0.0
        rows.append({"tick":tick, "outside_soot_fraction":fraction})
    (HERE / "replay-coverage.json").write_text(json.dumps(rows, indent=2) + "\n")
    print("maximum replay soot exclusion", max(row["outside_soot_fraction"] for row in rows), flush=True)


def replay():
    receipt = json.loads((MATRIX / "runs/192/replay/receipt.json").read_text())
    args = receipt["capture_command"]
    args[0] = str(CUBE / "dense-bench")
    args[args.index("--fps") + 1] = "60"
    args[args.index("--frames") + 1] = "78"
    output = HERE / "sparse-rendered-source.mp4"
    args[args.index("--output") + 1] = str(output)
    env = DRIVER["environment"]("dense", 192) | {
        "CUBEY_EXPLOSION_REPLAY":str(REPLAY), "VK_LAYER_VALIDATE_SYNC":"1",
    }
    log = HERE / "replay.log"
    with log.open("w") as stream:
        subprocess.run(args, env=env, stdout=stream, stderr=subprocess.STDOUT, check=True)
    text = log.read_text()
    assert DRIVER["RUN"]["GPU"] in text and not re.search(r"VUID-|SYNC-HAZARD|validation error", text, re.I)
    assert "material_grid=336x336x336 material_origin=-168,0,-168" in text
    assert re.findall(r"explosion_replay material=336x336x336 file=.*?/frame-(\d{4})\.rgba16f", text) == [
        f"{tick:04}" for tick in TICKS]
    DRIVER["check_stream"](output,frames=78,fps=60)
    print("Sparse replay consumed all 78 fields with shared optics", flush=True)


def draw_hud():
    HUD.mkdir(exist_ok=True)
    rows = json.loads((HERE / "tiles.json").read_text())
    assert [row["tick"] for row in rows] == list(TICKS)
    label_font = ImageFont.load_default(size=17)
    value_font = ImageFont.load_default(size=26)
    card_width = 286
    for row in rows:
        image = Image.new("RGBA",(WIDTH,HEIGHT))
        draw = ImageDraw.Draw(image)
        for x, title, count, color in (
            (38, "Airflow tiles", row["air_tiles"], (93,205,255,255)),
            (WIDTH-38-card_width, "Material tiles", row["material_tiles"], (255,179,105,255)),
        ):
            y = HEIGHT-114
            draw.rounded_rectangle((x,y,x+card_width,y+76), radius=8, fill=(13,21,30,220))
            draw.text((x+15,y+9), title, font=label_font, fill=color)
            draw.text((x+15,y+31), f"{count:,} / 110,592", font=value_font, fill=(241,244,248,255))
        image.save(HUD / f"{row['tick']:04}.png")


def encode():
    MEDIA.mkdir(parents=True, exist_ok=True)
    draw_hud()
    for name, source, poster in (
        ("dense-rendered",HERE / "dense/capture.mp4",60),
        ("sparse-rendered",HERE / "sparse-rendered-source.mp4",60),
        ("sparse-debug",HERE / "sparse/capture.mp4",43),
    ):
        DRIVER["check_stream"](source,frames=78,fps=60)
        stem = MEDIA / name
        mp4 = stem.with_suffix(".mp4")
        inputs = [*FF,"-i",source]
        if name == "sparse-debug":
            inputs += ["-framerate","30","-start_number","1","-i",HUD/"%04d.png",
                       "-filter_complex","[0:v]setpts=N/(30*TB)[slow];[slow][1:v]overlay=format=auto"]
        else:
            inputs += ["-vf","setpts=N/(30*TB)"]
        subprocess.run([*inputs,"-an","-frames:v","78","-r","30","-c:v","libx264","-crf","16",
                        "-pix_fmt","yuv420p","-movflags","+faststart","-threads","4",mp4],check=True)
        webm = stem.with_suffix(".webm")
        subprocess.run([*FF,"-i",mp4,"-an","-c:v","libvpx-vp9","-crf","24","-b:v","0",
                        "-deadline","good","-cpu-used","4","-threads","4",webm],check=True)
        subprocess.run([*FF,"-i",mp4,"-vf",f"select=eq(n\\,{poster-1})","-frames:v","1",
                        "-c:v","libwebp","-quality","91",stem.with_suffix(".webp")],check=True)
        for movie in (mp4,webm):
            DRIVER["check_stream"](movie,frames=78,fps=FPS)
        print(name, "78 frames at 30 fps", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    choices = {"prepare":prepare, "replay":replay, "encode":encode}
    parser.add_argument("action", choices=choices)
    choices[parser.parse_args().action]()
