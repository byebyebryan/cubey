#!/usr/bin/env python3
"""Render the Bowed Plumes pressure comparison from a native field capture."""

import argparse
import hashlib
import json
from pathlib import Path

import numpy as np
from PIL import Image, ImageColor


def velocity_divergence(velocity):
    """Match smoke_2d_divergence.comp, including zero at the domain edges."""
    result = np.zeros(velocity.shape[:2], dtype=np.float32)
    horizontal = velocity[1:-1, 2:, 0] - velocity[1:-1, :-2, 0]
    vertical = velocity[2:, 1:-1, 1] - velocity[:-2, 1:-1, 1]
    result[1:-1, 1:-1] = 0.5 * (horizontal + vertical)
    return result


def signed_image(field, limit, colors):
    negative, neutral, positive = np.array([ImageColor.getrgb(color) for color in colors])
    scaled = np.clip(field / limit, -1, 1)
    pixels = (
        neutral
        + np.maximum(-scaled, 0)[..., None] * (negative - neutral)
        + np.maximum(scaled, 0)[..., None] * (positive - neutral)
    )
    return Image.fromarray(np.rint(pixels).astype(np.uint8))


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("capture", type=Path, help="directory from the native capture recipe")
    parser.add_argument("output", type=Path, help="directory for WebPs and the media receipt")
    args = parser.parse_args()
    raw = args.capture / "raw"
    capture = json.loads((args.capture / "capture-provenance.json").read_text())
    settings = json.loads((raw / "native-settings.json").read_text())
    if (settings["scene"], settings["tick"], settings["grid_width"], settings["grid_height"]) != (
        "Bowed Plumes", 110, 1024, 1024
    ):
        raise ValueError("The saved crop is for Bowed Plumes at tick 110 on a 1024² grid.")

    shape = 1024, 1024
    pre_path = raw / "field_pre_projection.bin"
    post_path = raw / "field_post_projection.bin"
    before_path = raw / "divergence_pre_projection.bin"
    pressure_path = raw / "pressure_solved.bin"
    dye_path = args.capture / "native-dye.png"
    pre = np.fromfile(pre_path, dtype="<f4").reshape(*shape, 8)[..., 4:6]
    post_field = np.fromfile(post_path, dtype="<f4").reshape(*shape, 8)
    post = post_field[..., 4:6]
    before = np.fromfile(before_path, dtype="<f4").reshape(shape)
    pressure = np.fromfile(pressure_path, dtype="<f4").reshape(shape)
    for field in (pre, post_field, before, pressure):
        if not np.isfinite(field).all():
            raise ValueError("The native field contains non-finite values.")

    pre_error = float(np.max(np.abs(velocity_divergence(pre) - before)))
    gradient = 0.5 * np.stack((
        pressure[1:-1, 2:] - pressure[1:-1, :-2],
        pressure[2:, 1:-1] - pressure[:-2, 1:-1],
    ), axis=-1)
    projected = np.zeros_like(post)
    projected[1:-1, 1:-1] = pre[1:-1, 1:-1] - gradient
    projection_error = float(np.max(np.abs(projected - post)))
    if max(pre_error, projection_error) > 1e-6:
        raise ValueError("The two velocity fields do not match the native pressure step.")
    after = velocity_divergence(post)

    # The PNG and the buffers use the same top-down raster orientation.
    dye = Image.open(dye_path).convert("RGB")
    rgb = np.asarray(dye, dtype=np.float32)
    dye_contrast = rgb[..., 0] - rgb[..., 2]
    field_contrast = post_field[..., 0] - post_field[..., 2]
    orientation = float(np.corrcoef(dye_contrast.ravel(), field_contrast.ravel())[0, 1])
    if orientation < 0.8:
        raise ValueError("The native dye image does not align with the field raster.")

    lo, hi = 275, 749
    size = hi - lo
    crop = np.s_[lo:hi, lo:hi]
    patch_x, patch_y, patch_size = 496, 465, 32
    patch = np.s_[patch_y:patch_y + patch_size, patch_x:patch_x + patch_size]
    # Match the sign convention of signed_scalar_color in the single-plume film.
    # Pressure has its own violet/amber key, as in the 5x5 Jacobi illustration.
    divergence_colors = ["#2e82ff", "#14171c", "#f54f30"]
    pressure_colors = ["#a88ef4", "#191c28", "#f3b369"]
    divergence_limit, pressure_limit = 0.3, 0.6
    views = {
        "dye": (dye.crop((lo, lo, hi, hi)), dye_path),
        "before": (signed_image(before[crop], divergence_limit, divergence_colors), before_path),
        "after": (signed_image(after[crop], divergence_limit, divergence_colors), post_path),
        "field": (signed_image(pressure[crop], pressure_limit, pressure_colors), pressure_path),
    }
    args.output.mkdir(parents=True, exist_ok=True)
    assets = {}
    for name, (image, source) in views.items():
        path = args.output / f"smoke-2d-pressure-{name}.webp"
        image.save(path, quality=88, method=6)
        assets[name] = {
            "file": path.name, "width": size, "height": size, "bytes": path.stat().st_size,
            "sha256": sha256(path), "source": source.name, "sourceSha256": sha256(source),
        }

    vectors = []
    for y in np.linspace(lo + 42, hi - 43, 6).astype(int):
        for x in np.linspace(lo + 42, hi - 43, 6).astype(int):
            u, v = pre[y, x]
            vectors.append({
                "x": round((x + 0.5 - lo) / size, 5), "y": round((y + 0.5 - lo) / size, 5),
                "u": round(float(u), 6), "v": round(float(v), 6),
            })

    result = {
        "capture": capture,
        "settings": settings,
        "fieldComparison": {
            "maxPreDivergenceError": pre_error, "maxProjectionError": projection_error,
            "dyeRasterCorrelation": orientation, "cropPixels": [lo, lo, hi, hi],
            "patchPixels": [patch_x, patch_y, patch_size, patch_size],
            "patchSignedMeanBefore": float(before[patch].mean()),
            "patchSignedMeanAfter": float(after[patch].mean()),
        },
        "presentation": {
            "tick": settings["tick"], "gridSize": settings["grid_width"], "vectors": vectors,
            "patch": {"x": (patch_x - lo) / size, "y": (patch_y - lo) / size,
                      "width": patch_size / size, "height": patch_size / size},
            "divergence": {
                "limit": divergence_limit, "colors": divergence_colors,
                "meanBefore": float(np.abs(before[crop]).mean()),
                "meanAfter": float(np.abs(after[crop]).mean()),
            },
            "pressure": {"limit": pressure_limit, "colors": pressure_colors},
        },
        "assets": assets,
    }
    (args.output / "smoke-2d-pressure.json").write_text(json.dumps(result, indent=2) + "\n")


if __name__ == "__main__":
    main()
