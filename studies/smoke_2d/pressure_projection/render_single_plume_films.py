#!/usr/bin/env python3
"""Build the source-controlled Smoke 2D lesson films from synchronized masters."""

import argparse
import hashlib
import json
import re
import subprocess
from pathlib import Path


ROOT = Path(__file__).resolve().parents[3]
CAPTURE = Path(__file__).with_name("capture_single_plume.py")
RENDER_SHADER = Path(__file__).with_name("single_plume_render.glsl")
INJECTORS = ROOT / "projects/fluid/sim/smoke_2d/smoke_2d_injectors.cpp"
RESOURCES = ROOT / "projects/fluid/sim/smoke_2d/smoke_2d_gpu_resources.cpp"
NATIVE_SHADER = ROOT / "projects/fluid/sim/smoke_2d/shaders/smoke_2d_render.frag"
DEFAULT_RECEIPT = ROOT / "site/media/receipts/smoke-2d-single-plume.json"
FLOW_NAME = "smoke-2d-single-plume-flow.mp4"
FLOW_POSTER_NAME = "smoke-2d-single-plume-flow.webp"
FLOW_OPENING_NAME = "smoke-2d-single-plume-source-off.webp"
PROJECTION_NAME = "smoke-2d-single-plume-projection.mp4"
PROJECTION_POSTER_NAME = "smoke-2d-single-plume-projection.webp"
MOBILE_NAME = "smoke-2d-single-plume-projection-mobile.mp4"
MOBILE_POSTER_NAME = "smoke-2d-single-plume-projection-mobile.webp"
FRAME_COUNT = 180
FPS = 30
FLOW_POSTER_FRAME = 30
FLOW_OPENING_FRAME = 90
PROJECTION_POSTER_FRAME = 135
FONT = Path("/usr/share/fonts/noto/NotoSans-SemiBold.ttf")


def sha256(path):
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for block in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def run(args, *, capture=False):
    return subprocess.run(args, check=True, text=True, capture_output=capture)


def probe(path):
    result = run([
        "rtk", "proxy", "ffprobe", "-v", "error", "-select_streams", "v:0",
        "-show_entries", "stream=width,height,r_frame_rate,avg_frame_rate,nb_frames",
        "-show_entries", "format=duration", "-of", "json", str(path),
    ], capture=True)
    payload = json.loads(result.stdout)
    stream = payload["streams"][0]
    frame_rate = stream.get("avg_frame_rate") or stream["r_frame_rate"]
    numerator, denominator = (int(value) for value in frame_rate.split("/", 1))
    frames = stream.get("nb_frames")
    if frames in (None, "N/A"):
        raise ValueError(f"{path} does not report a finite video frame count")
    metadata = {
        "width": int(stream["width"]),
        "height": int(stream["height"]),
        "fps": numerator / denominator,
        "frames": int(frames),
        "durationSeconds": float(payload["format"]["duration"]),
    }
    if (metadata["width"], metadata["height"], metadata["fps"], metadata["frames"]) != (
        800, 716, 30.0, FRAME_COUNT
    ) or abs(metadata["durationSeconds"] - 6.0) > 1e-6:
        raise ValueError(f"{path} must be 800x716, 180 frames at 30 fps; got {metadata}")
    return metadata


def relative(path):
    try:
        return path.resolve().relative_to(ROOT).as_posix()
    except ValueError:
        return str(path.resolve())


def archived_capture(path):
    """Read native capture provenance beside a retained master when available."""
    for name in ("capture-provenance.json", "smoke-2d-single-plume.json"):
        receipt = path.parent / name
        if receipt.is_file():
            payload = json.loads(receipt.read_text())
            result = {"receipt": relative(receipt), "receiptSha256": sha256(receipt), **payload}
            for log_name in ("flow-native.log", "projection-native.log"):
                log = path.parent / log_name
                if log.is_file():
                    result.setdefault("captureLogs", {})[log_name] = {
                        "path": relative(log), "sha256": sha256(log)
                    }
                    if "SwiftShader Device (Subzero)" in log.read_text(errors="replace"):
                        result["device"] = "SwiftShader Device (Subzero)"
            return result

    review_dir = path.parent
    overlay = review_dir / "native-overlay"
    log = review_dir / "capture.log"
    density_log = review_dir / "densities.log"
    shader_source = review_dir / "spacing-20.frag"
    binary = overlay / "smoke_2d"
    shader_binary = overlay / "shaders/smoke_2d_render.frag.spv"
    result = {"master": relative(path), "masterSha256": sha256(path)}
    if log.is_file():
        result["captureLog"] = {"path": relative(log), "sha256": sha256(log)}
        log_text = log.read_text(errors="replace")
        if "SwiftShader Device (Subzero)" in log_text:
            result["device"] = "SwiftShader Device (Subzero)"
    if density_log.is_file():
        result["densityLog"] = {"path": relative(density_log), "sha256": sha256(density_log)}
        if "SwiftShader Device (Subzero)" in density_log.read_text(errors="replace"):
            result["device"] = "SwiftShader Device (Subzero)"
    if shader_source.is_file():
        result["shaderSource"] = {"path": relative(shader_source), "sha256": sha256(shader_source)}
    if binary.is_file():
        result["binarySha256"] = sha256(binary)
    if shader_binary.is_file():
        result["shaderSha256"] = sha256(shader_binary)
    return result


def parse_track(path):
    content = path.read_text()
    match = re.search(r"export\s+const\s+cropTop\s*=\s*\[([^\]]+)\]", content)
    if not match:
        raise ValueError(f"no cropTop array in verified design track: {path}")
    values = [int(value.strip()) for value in match.group(1).split(",") if value.strip()]
    return validate_track(values)


def validate_track(values):
    if len(values) != FRAME_COUNT or any(type(value) is not int or not 0 <= value <= 510 for value in values):
        raise ValueError(f"cropTop must contain {FRAME_COUNT} values in [0, 510]")
    return values


def track_expr(values, frame_index):
    """Emit a balanced expression indexed by the current decoded frame."""

    def branch(start, stop):
        if stop - start == 1:
            return str(values[start])
        middle = (start + stop) // 2
        return (f"if(lt({frame_index}\\,{middle})\\,"
                f"{branch(start, middle)}\\,{branch(middle, stop)})")

    return branch(0, len(values))


def ensure_movie_layout(args, output_dir, top_values, *, mobile):
    output = output_dir / (MOBILE_NAME if mobile else PROJECTION_NAME)
    width, height = (640, 690) if mobile else (960, 500)
    # PTS is shared by crop and overlay filters; their frame counters differ by one.
    crop_y = track_expr(top_values, "round(t*30)")
    if mobile:
        # The top row gives the overview a compact, uncropped portrait panel.
        overview_x, overview_y = 246, 35
        overview_width, overview_height = 148, 265
        locator_x, locator_width, locator_height = 49, 59, 59
        locator_y = f"({crop_y})*265/716"
        detail_y, detail_size = 335, 320
        before_x, after_x = 0, 320
        labels = (
            f"drawtext=fontfile={FONT}:text='Plume overview':fontcolor=white:fontsize=28:x=(640-text_w)/2:y=3",
            f"drawtext=fontfile={FONT}:text='Before projection':fontcolor=white:fontsize=28:x=(320-text_w)/2:y=303",
            f"drawtext=fontfile={FONT}:text='After projection':fontcolor=white:fontsize=28:x=320+(320-text_w)/2:y=303",
        )
    else:
        # Desktop gives each detail its own square column and preserves the dye portrait.
        overview_x, overview_y = 0, 35
        overview_width, overview_height = 240, 430
        locator_x, locator_width, locator_height = 80, 96, 96
        locator_y = f"({crop_y})*430/716"
        detail_y, detail_size = 70, 360
        before_x, after_x = 240, 600
        labels = (
            f"drawtext=fontfile={FONT}:text='Plume overview':fontcolor=white:fontsize=28:x=(240-text_w)/2:y=3",
            f"drawtext=fontfile={FONT}:text='Before projection':fontcolor=white:fontsize=28:x=240+(360-text_w)/2:y=3",
            f"drawtext=fontfile={FONT}:text='After projection':fontcolor=white:fontsize=28:x=600+(360-text_w)/2:y=3",
        )

    detail_crop = f"crop=160:160:134:{crop_y}:exact=1"
    locator_crop = (
        f"crop=160:160:134:{crop_y}:exact=1,"
        "drawbox=x=0:y=0:w=160:h=160:color=0xF7DB95@0.95:t=3,"
        f"scale={locator_width}:{locator_height}:flags=lanczos,setsar=1"
    )
    locator_filter = (
        f"[0:v]setpts=PTS-STARTPTS,format=yuv444p,crop=400:716:0:0,split=2[overviewraw][locatorraw];"
        f"[overviewraw]scale={overview_width}:{overview_height}:flags=lanczos,setsar=1[overviewbase];"
        f"[locatorraw]{locator_crop}[locator];"
        f"[overviewbase][locator]overlay=x={locator_x}:y={locator_y}:eval=frame:format=yuv444[overview]"
    )
    filters = [
        f"color=c=0x0E171B:s={width}x{height}:r={FPS}:d=6,format=yuv444p[base]",
        locator_filter,
        "[1:v]setpts=PTS-STARTPTS,format=yuv444p,crop=400:716:0:0," + detail_crop +
        f",scale={detail_size}:{detail_size}:flags=lanczos,setsar=1[before]",
        "[1:v]setpts=PTS-STARTPTS,format=yuv444p,crop=400:716:400:0," + detail_crop +
        f",scale={detail_size}:{detail_size}:flags=lanczos,setsar=1[after]",
        f"[base][overview]overlay=x={overview_x}:y={overview_y}:format=yuv444[row1]",
        f"[row1][before]overlay=x={before_x}:y={detail_y}:format=yuv444[row2]",
        f"[row2][after]overlay=x={after_x}:y={detail_y}:format=yuv444[row3]",
        "[row3]" + ",".join(labels) + ",format=yuv420p[out]",
    ]
    run([
        "rtk", "proxy", "ffmpeg", "-hide_banner", "-loglevel", "error", "-y",
        "-i", str(args.overview_master), "-i", str(args.projection_master),
        "-filter_complex", ";".join(filters), "-map", "[out]", "-an", "-frames:v", str(FRAME_COUNT),
        "-c:v", "libx264", "-crf", "18", "-preset", "medium", "-pix_fmt", "yuv420p",
        "-movflags", "+faststart", str(output),
    ])
    return output


def make_poster(source, destination, frame):
    run([
        "rtk", "proxy", "ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-i", str(source),
        "-vf", rf"select=eq(n\,{frame})", "-frames:v", "1",
        "-c:v", "libwebp", "-quality", "86", str(destination),
    ])


def inspect_asset(path, source, *, frame_index=None):
    result = {
        "bytes": path.stat().st_size,
        "sha256": sha256(path),
        "source": relative(source),
        "sourceSha256": sha256(source),
    }
    if frame_index is not None:
        result["frameIndex"] = frame_index
        result["videoSeconds"] = frame_index / FPS
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--flow-master", required=True, type=Path,
                        help="the retained 20-grid dye-and-arrows master")
    parser.add_argument("--projection-master", required=True, type=Path,
                        help="the synchronized pre/post divergence master")
    parser.add_argument("--overview-master", type=Path,
                        help="co-registered dye master; defaults to the projection master's sibling flow-native.mp4")
    parser.add_argument("--track-file", type=Path,
                        help="the reviewed cropTop track.js; omitted to reuse the receipt track")
    parser.add_argument("--output", type=Path, default=ROOT / "site/public/media")
    parser.add_argument("--receipt", type=Path, default=DEFAULT_RECEIPT)
    args = parser.parse_args()
    args.flow_master = args.flow_master.resolve()
    args.projection_master = args.projection_master.resolve()
    args.overview_master = (args.overview_master or args.projection_master.parent / "flow-native.mp4").resolve()
    args.output = args.output.resolve()
    args.receipt = args.receipt.resolve()
    args.output.mkdir(parents=True, exist_ok=True)
    if not FONT.is_file():
        raise FileNotFoundError(f"the checked Noto Sans font is missing: {FONT}")
    flow_meta = probe(args.flow_master)
    overview_meta = probe(args.overview_master)
    projection_meta = probe(args.projection_master)
    if flow_meta != overview_meta or overview_meta != projection_meta:
        raise ValueError("all three masters must have identical frame timing and geometry")

    track_source = None
    head_source = None
    prior_tracking = {}
    if args.track_file is not None:
        top_values = parse_track(args.track_file.resolve())
        track_source = args.track_file.resolve()
        candidate = track_source.parent.parent / "review/head.json"
        if candidate.is_file():
            head_source = candidate
    else:
        prior_receipt = json.loads(args.receipt.read_text())
        prior_tracking = prior_receipt["tracking"]
        top_values = validate_track(prior_tracking["topByFrame"])

    flow = args.output / FLOW_NAME
    if args.flow_master != flow:
        run([
            "rtk", "proxy", "ffmpeg", "-hide_banner", "-loglevel", "error", "-y",
            "-i", str(args.flow_master), "-map", "0:v:0", "-c:v", "copy", "-an",
            "-movflags", "+faststart", str(flow),
        ])
    flow_poster = args.output / FLOW_POSTER_NAME
    flow_opening = args.output / FLOW_OPENING_NAME
    desktop = ensure_movie_layout(args, args.output, top_values, mobile=False)
    mobile = ensure_movie_layout(args, args.output, top_values, mobile=True)
    desktop_poster = args.output / PROJECTION_POSTER_NAME
    mobile_poster = args.output / MOBILE_POSTER_NAME
    make_poster(flow, flow_poster, FLOW_POSTER_FRAME)
    make_poster(flow, flow_opening, FLOW_OPENING_FRAME)
    make_poster(desktop, desktop_poster, PROJECTION_POSTER_FRAME)
    make_poster(mobile, mobile_poster, PROJECTION_POSTER_FRAME)

    git_revision = run(["git", "-C", str(ROOT), "rev-parse", "HEAD"], capture=True).stdout.strip()
    working_tree_dirty = bool(run(["git", "-C", str(ROOT), "status", "--porcelain"],
                                  capture=True).stdout.strip())
    native_sources = {relative(path): sha256(path) for path in (INJECTORS, RESOURCES, NATIVE_SHADER)}
    native_receipt_path = args.projection_master.parent / "smoke-2d-single-plume.json"
    if not native_receipt_path.is_file():
        native_receipt_path = args.projection_master.parent / "capture-provenance.json"
    archived_projection = archived_capture(args.projection_master)
    archived_overview = archived_capture(args.overview_master)
    archived_flow = archived_capture(args.flow_master)
    assets = {
        FLOW_NAME: inspect_asset(flow, args.flow_master),
        FLOW_POSTER_NAME: inspect_asset(flow_poster, flow, frame_index=FLOW_POSTER_FRAME),
        FLOW_OPENING_NAME: inspect_asset(flow_opening, flow, frame_index=FLOW_OPENING_FRAME),
        PROJECTION_NAME: {
            **inspect_asset(desktop, args.projection_master),
            "overviewSource": relative(args.overview_master),
            "overviewSourceSha256": sha256(args.overview_master),
        },
        PROJECTION_POSTER_NAME: inspect_asset(desktop_poster, desktop, frame_index=PROJECTION_POSTER_FRAME),
        MOBILE_NAME: {
            **inspect_asset(mobile, args.projection_master),
            "overviewSource": relative(args.overview_master),
            "overviewSourceSha256": sha256(args.overview_master),
        },
        MOBILE_POSTER_NAME: inspect_asset(mobile_poster, mobile, frame_index=PROJECTION_POSTER_FRAME),
    }
    receipt = {
        "sourceRevision": git_revision,
        "composition": {
            "revision": git_revision,
            "renderRecipeSha256": sha256(Path(__file__)),
            "captureRecipeSha256": sha256(CAPTURE),
            "shaderSourceSha256": sha256(RENDER_SHADER),
            "dirtyWorkingTree": working_tree_dirty,
        },
        "nativeSourceSha256": native_sources,
        "captureRecipe": relative(CAPTURE),
        "renderRecipe": relative(Path(__file__)),
        "nativeFixture": {
            "grid": [512, 512], "frames": FRAME_COUNT, "fps": FPS,
            "simulationStepSeconds": 1 / 60,
            # The pulse in capture_single_plume.py is evaluated at the end of each tick.
            "sourceRiseEndSeconds": 0.14, "sourceFadeStartSeconds": 1.36,
            "sourceOffVideoSeconds": 1.55,
            "velocityArrowGrid": 20, "rasterCropUv": [0.255, 0.015, 0.49, 0.88],
            "divergenceDisplayLimit": 0.125,
            "syncNote": "The overview and divergence masters replay the same fixture with the same native executable. Matching 30 fps frame indices align the views. Each divergence frame contains both the before and after measurements.",
        },
        "nativeMasters": {
            "flow": {"source": relative(args.flow_master), **flow_meta, "sha256": sha256(args.flow_master)},
            "overview": {"source": relative(args.overview_master), **overview_meta,
                         "sha256": sha256(args.overview_master)},
            "projection": {"source": relative(args.projection_master), **projection_meta,
                           "sha256": sha256(args.projection_master)},
        },
        "nativeCaptureProvenance": {
            "standaloneDenseFlow": archived_flow,
            "overview": archived_overview,
            "projection": {
                "archivedReceipt": relative(native_receipt_path) if native_receipt_path.is_file() else None,
                "archivedReceiptSha256": sha256(native_receipt_path) if native_receipt_path.is_file() else None,
                **archived_projection,
            },
        },
        "tracking": {
            "x": 134, "width": 160, "height": 160, "topLimit": [0, 510],
            "smoothFrames": 9,
            "topDataSource": relative(head_source) if head_source else prior_tracking.get("topDataSource"),
            "topDataSha256": sha256(head_source) if head_source else prior_tracking.get("topDataSha256"),
            "reviewedTrackSource": relative(track_source) if track_source else prior_tracking.get("reviewedTrackSource"),
            "reviewedTrackSha256": sha256(track_source) if track_source else prior_tracking.get("reviewedTrackSha256"),
            "topByFrame": top_values,
        },
        "labels": {"font": str(FONT), "fontSha256": sha256(FONT), "fontPixelsAt640Width": 28,
                   "text": ["Plume overview", "Before projection", "After projection"]},
        "layouts": {
            "desktop": {"width": 960, "height": 500, "labelHeight": 35,
                        "overview": [0, 35, 240, 430], "before": [240, 70, 360, 360],
                        "after": [600, 70, 360, 360], "controlsReserveBottom": 35},
            "mobile": {"width": 640, "height": 690, "labelHeight": 35,
                       "overview": [246, 35, 148, 265], "before": [0, 335, 320, 320],
                       "after": [320, 335, 320, 320], "controlsReserveBottom": 35},
        },
        "assets": assets,
    }
    args.receipt.parent.mkdir(parents=True, exist_ok=True)
    args.receipt.write_text(json.dumps(receipt, indent=2) + "\n")
    print(json.dumps({"output": str(args.output), "receipt": str(args.receipt), "assets": assets}, indent=2))


if __name__ == "__main__":
    main()
