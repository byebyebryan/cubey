# Smoke 2D pressure projection capture

## The teaching grid

The opening asks why dye keeps rising after the source stops. A 7 × 5
advection example shows how velocity carries dye and velocity itself.
A fresh 5 × 5 patch isolates one push. [The model](../../../site/public/scripts/pressure-patch.js)
computes the diagrams at build time. One edge carries 1.35 units of flow
upward into C. The first two Jacobi passes and the GPU walkthrough use the
[same estimates](../../../site/public/scripts/jacobi-grid.js). Flow stays
fixed for all 32 passes. A zero-pressure rim and unit spacing give a final
inflow of 0.73527 and outflow of 0.73526 at C.

To trace dye, average opposite edge velocities at each interior center, keep
that field fixed, and take three unit steps with the advection example’s
backtrace and bilinear interpolation. The first sample for C lands about
0.482 cells below its center. The rim stays clear. The display brightens
faint dye without feeding that adjustment back into the next lookup.
[Grid tests](../../../site/tools/pressure-grid.test.mjs) cover both calculations.

The recordings below use the native cell-centered solver with a distributed
source and evolving velocity. Their captures, timings and measured divergence
are independent of this small illustration.

## The row comparison

The [seven-row example](../../../site/src/lib/velocity-rows.ts) is a separate
calculation. Velocity is horizontal and constant along each row. Start with
one moving row between six still ones. Apply each operation independently.
Advection samples the same speed upstream. Local damping multiplies each
speed by 0.8. The explicit viscosity update adds 0.2 times each neighbor’s
speed difference, using only the old rows. The three middle speeds change
from (0, 1, 0) to (0.2, 0.6, 0.2). The two outermost rows first receive
momentum on step three. The short illustration and the longer study use
the same values. These weights are chosen for the illustration. The native
plume uses local velocity damping and has no separate viscosity pass.

In the two-speck example the same central speed is flanked by speeds 1.5
and 0.5. In this horizontal flow, the difference across the center determines
the curl, while the departure from the neighbors’ average determines the
viscous change. The [row tests](../../../site/tools/velocity-rows.test.mjs)
check both examples and the total momentum over all three steps.

## Single-plume lesson films

A stationary source adds dye and upward momentum. The source indicator follows
the prescribed pulse in `capture_single_plume.py`. It rises from 0 to 0.14 s
and fades from 1.36 to 1.55 s with smoothstep ramps. Frame zero shows the
first update, so frame *i* samples the scene clock at (*i* + 1) / 30 seconds.
This shows the input strength, independent of the velocity measured in the
recording. The dye keeps rising after the pulse ends. The flow film pairs the dye
with velocity arrows sampled on a 20 × 20 lattice across the simulation domain.
The 800 × 716 recording used SwiftShader. The delivery MP4 retains its encoded
video stream and moves the index to the front for streaming.

For projection, the stationary overview and the divergence fields come from
the same archived fixture, crop and frame index. The Before panel reads the
solver’s divergence buffer. After measures divergence again from the corrected
velocity, using the same stencil, boundary rule and signed color scale.
The 160 × 160 crop stays at x = 134 and follows the leading dye edge vertically.
The receipt contains all 180 positions of its smoothed track. Both close-ups
use the same coordinates on every frame. The desktop composition places the
overview at left. The phone composition places it above the two close-ups.
The flow player starts on frame 30 at 1 second, with the source on.
The gallery and lesson opening share `smoke-2d-single-plume-source-off.webp`,
frame 90 of that same film at 3 seconds. The player’s source-off cue returns
to that frame. The gallery hover excerpt starts at 1 second and lasts 3.5
seconds. Both projection posters show frame 135 at 4.5 seconds. Each asset in the
[single-plume receipt](../../../site/media/receipts/smoke-2d-single-plume.json)
records its own poster frame. The divergence key is blue for net inflow,
warm red for net outflow and dark gray near zero, on a shared ±0.125 scale.

To reproduce the delivery films from the retained masters, run these commands
from the repository root. The receipt supplies all 180 camera positions.
The source checkout contains the web films and posters. Exact recomposition
also requires the three archived input recordings listed below, FFmpeg with
libx264, libwebp and drawtext, and the Noto Sans SemiBold font identified in
the receipt.

```sh
study=studies/smoke_2d/pressure_projection
archive=outputs/site/smoke-2d-motion-review/outlined
out=$(mktemp -d)
rtk proxy cp site/media/receipts/smoke-2d-single-plume.json "$out/receipt.json"
rtk proxy python3 "$study/render_single_plume_films.py" \
  --flow-master outputs/site/smoke-2d-film-design/review/flow-20.mp4 \
  --overview-master "$archive/flow-native.mp4" \
  --projection-master "$archive/projection-native.mp4" \
  --receipt "$out/receipt.json" --output "$out"
```

For a fresh native run, first build the dev Smoke 2D target. Then run
`rtk proxy python3 "$study/capture_single_plume.py" "$out/native"`. Pass
`$out/native/flow-native.mp4` for both flow and overview and
`$out/native/projection-native.mp4` for projection.

## Single-plume curl and confinement films

The curl film places rendered dye beside the signed native curl buffer. Curl is
written by `smoke_2d_curl.comp` before the separate
`smoke_2d_vorticity.comp` confinement pass; this film runs with confinement
strength 5. The comparison film shows dye from the same single-plume fixture
with confinement off (0) at left and on (5) at right. Both runs use a 512 × 512
grid and stop the source pulse after 1.55 seconds. The curl poster is frame 90
(3 seconds); the comparison poster is frame 135 (4.5 seconds).

The approved films and posters are tracked under `site/public/media` and
indexed by `site/media/manifest.json`. A clean-checkout site build uses these
files directly. The earlier scratch capture under
`outputs/site/smoke-2d-spin-in-sim/` is retained only as local provenance; the
fresh capture below does not read that ignored directory or any report output.

From the repository root, build the dev Smoke 2D target and capture a fresh
native run into a new directory:

```sh
# Select the same SwiftShader Vulkan ICD used for the approved capture on this host.
export VK_DRIVER_FILES=/opt/google/chrome/vk_swiftshader_icd.json
rtk proxy cmake --build build/dev --target smoke_2d
study=studies/smoke_2d/pressure_projection
out=$(mktemp -d)
rtk proxy python3 "$study/capture_vorticity_films.py" --output "$out/vorticity"
```

The helper reuses the single-plume injector overlay, records source and shader
hashes, captures the 5 and 0 runs with synchronization validation, and writes
native masters, the two delivery films, posters, logs, and
`capture-provenance.json` into the requested directory. It needs the existing
`build/dev` compile database and Vulkan dependencies, `glslangValidator`, and
FFmpeg with `libx264` and WebP support plus ImageMagick `identify` for poster
dimension checks. The receipt reports the actual Vulkan device for each native
run.

The original export stage is also exactly reproducible from the two archived
raw masters listed in [the vorticity receipt](../../../site/media/receipts/smoke-2d-vorticity.json).
Those ignored files are inputs only for replaying the original bytes; they are
not prerequisites for a fresh native capture or the site build.

## Bowed Plumes contact frame

This study captures the native Bowed Plumes solver at a fixed headless tick. Its
temporary readback overlay copies the in-place velocity field after vorticity
and before the divergence pass. After the same simulation submission completes,
it reads that snapshot, the corrected field, Cubey's native divergence and
pressure buffers, active injectors, and the native dye render. The study builds
its overlay from local copies of the two instrumented files.

## Reproduce the capture

From the repository root:

```sh
rtk proxy python3 studies/smoke_2d/pressure_projection/capture_native.py 110
```

The default destination is the fresh directory
`outputs/site/smoke-2d-pressure-prototype/capture-tick-110/`. Choose another
fresh path with
`--output outputs/site/smoke-2d-pressure-prototype/capture-rerun-NAME` when
repeating the capture. Each run keeps its two overlay source files, two
recompiled objects, and relinked executable under that same destination. It
reads compile flags and the link line from `build/dev`, while writing no build
outputs there.

The command runs the native `smoke_2d` application with a 1024×1024 grid and
render target, `--headless`, fixed PNG timing, 40 Jacobi pressure iterations,
`--require-validation`, and `VK_LAYER_VALIDATE_SYNC=1`. Tick 110 uses the
native float timestep `0.01666666753590107` seconds, reaches simulation elapsed
time `1.8333334289491177` seconds, and advances the Bowed Plumes choreography
clock to `3.6666668578982353` seconds. Tick numbers are one-based solver steps.
The `native-settings.json` file records the runtime values at full precision.

At this tick the authored amber and cyan dye sources are active, along with
eight dye-free rotational force sources. Injection, curl, and vorticity run
before divergence is measured. The pressure solve and velocity projection run
afterward, so the difference between the saved pre- and post-projection fields
isolates the projection performed after those authored inputs and passes.

The raw layout is:

- `raw/field_pre_projection.bin` and `raw/field_post_projection.bin`: one
  little-endian float32 `dye vec4 + velocity vec4` record per cell.
- `raw/divergence_pre_projection.bin` and `raw/pressure_solved.bin`: one
  little-endian float32 scalar per cell. Pressure uses the solver's grid scaling.
- `raw/injectors.bin`: ten native 12-float injector records.
- `native-dye.png`: the native render at the same tick and full-domain view.
- `ordinary-baseline.png`: a control run without the snapshot copy. The
  decoded RGBA pixels are checked against `native-dye.png` before the producer
  succeeds.
- `capture-provenance.json` and the two run logs: source hashes, executable
  hash, GPU, output identity, and validation settings.

The native divergence shader uses centered differences
`0.5*((u[x+1]-u[x-1])+(v[y+1]-v[y-1]))`; it writes zero on the outer grid rows
and columns. The projection shader subtracts the matching centered pressure
gradient and also zeros edge velocity. The secondary verifier retained in the
ignored output directory recomputes both fields from the captured velocity and
checks pre-projection parity against Cubey's divergence buffer.

## Prepare the site media

The site derivatives use the initial verified capture in
`outputs/site/smoke-2d-pressure-prototype/`. Render a fresh set in a scratch directory.

```sh
out=$(rtk proxy mktemp -d)
rtk proxy uv run --offline --no-project --with numpy --with pillow python site/tools/prepare-smoke-pressure-study.py outputs/site/smoke-2d-pressure-prototype "$out"
```

To prepare media from a fresh producer run, use its output directory as the
first argument, for example
`outputs/site/smoke-2d-pressure-prototype/capture-tick-110`. The renderer and
canonical site receipt are [prepare-smoke-pressure-study.py](../../../site/tools/prepare-smoke-pressure-study.py)
and [smoke-2d-pressure.json](../../../site/media/receipts/smoke-2d-pressure.json).
The page receipt uses a 474×474 crop at native grid origin (275, 275), a shared
divergence panel range of ±0.3, and a pressure range of ±0.6 solver units.
Both divergence panels use the same sign colors as the single-plume film.
The wider scale preserves detail where the plumes meet. Pressure uses a
separate violet-to-amber ramp, matching the low and high estimates on the
teaching grid. Changing the ramps leaves the raw fields, crop and measurements
unchanged. Compare the source hashes and statistics in the receipt before
importing new WebPs and their byte counts and hashes into the media manifest.

The optional ignored `outputs/site/smoke-2d-pressure-prototype/validate_fields.py`
reports a separate 480×480 crop at (272, 272), with a 98th-percentile shared
divergence scale. For the original capture it measures mean absolute
divergence `0.0391215 → 0.0271876`. Those values belong to that secondary ROI;
the canonical page comparison and its measurements are in the linked site
receipt.

Before choosing tick 110, the stock native headless scene was visually checked
at ticks 90, 100, 110, and 120. The wakes remain apart at 90, first touch near
100, show a clear amber/cyan contact at 110, and have developed into a larger
fold by 120. The stills are retained under
`outputs/site/smoke-2d-pressure-prototype/probes/`.
