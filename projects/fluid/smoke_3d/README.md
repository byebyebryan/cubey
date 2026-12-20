# Smoke 3D · Bowed Plumes

Two colored plumes approach diagonally at slightly different depths. A brief twist folds the seam between them. Freeze the motion and orbit the fold to see the amber behind the cyan.

## Try it

From a configured release build at the repository root, run

```sh
cmake --build build/release --target cubey_project_smoke_3d
./build/release/projects/fluid/smoke_3d/smoke_3d
./build/release/projects/fluid/smoke_3d/smoke_3d --pre-roll 118 --freeze
```

Drag with the left button to orbit, scroll to zoom or press V for a quarter turn. The camera still works when paused. **Front** and **Side** restore the two reference views. Space pauses or resumes, R restarts with the current controls, **Step** advances one update and **Replay** repeats the approach. Escape closes the window.

D cycles through the shaded volume, amber, cyan, dye slice, velocity slice and camera-facing layer. The single-dye views isolate the visible pigment while retaining both dyes in the light volumes. **Z slice** selects a grid-aligned section. **Depth** moves the camera-facing plane in grid units, with positive depth toward the viewer. Set **Depth offset** to zero and restart to put both nozzles in the same plane. Set **Twist** to zero to remove the authored turn.

## Follow the air

The [dense solver](../sim/smoke_3d/) carries two passive dyes in one velocity field. It uses midpoint backtracing and a limited return-trip correction. Local vorticity confinement reinforces rolls. The nozzles add velocity and dye, while the short turn at contact adds velocity only. The simulation has no combustion or expansion step.

Pressure uses a backward difference for divergence, 26 weighted Jacobi passes starting with the previous pressure, and a forward pressure difference to correct velocity. In the interior, the six signed contributions are the three velocities at a grid point and the negatives of the matching components one grid point lower. The native six-face lesson uses these exact samples. Transport samples the stored vector field directly. Boundary sampling clamps to the nearest edge and the scene damps motion and dye near the box.

Both dyes contribute to opacity and to the optical depth along each of two light paths. The renderer marches the dense volume and can terminate opaque rays early. It reuses the light volumes when only the camera moves. The independent [Fire 3D](../fire_3d/) and [Explosion 3D](../explosion_3d/) projects retain their Pyro solver.

## Reproduce the view

```sh
./build/release/projects/fluid/smoke_3d/smoke_3d --headless --grid-width 384 \
  --pre-roll 27 --frames 162 --capture video --fps 30 \
  --width 1920 --height 1080 --output /tmp/bowed-3d.mp4
./build/release/projects/fluid/smoke_3d/smoke_3d --headless --grid-width 384 \
  --pre-roll 118 --freeze --orbit 360 --frames 121 --capture video --fps 24 \
  --width 1024 --height 576 --output /tmp/turn.mp4
```

The simulation advances at 30 Hz in the window. Headless capture advances one tick per frame unless frozen. The gallery presents all 162 frames of the 30 fps master at 24 fps. Step 118 appears 3.75 seconds into the web film. To scan the same volume, use `--pre-roll 118 --freeze --debug-view layer --layer-depth 8 --sweep -28 --frames 57 --fps 12` at 1280 × 720. Video output needs libav.

The default grid is 240 × 160 × 140. Widths of 144, 192, 240, 288, 336 and 384 preserve the aspect ratio. The largest grid needs about 1.11 GiB for eleven half-precision images before device overhead, output and optional readback. Vulkan must support filtered R, RG and RGBA half-float storage, extended storage formats and eleven sampled volumes.

The [field tests](../tests/smoke_3d.py) check both dyes, the two light paths, the pressure correction and frozen views. See the [capture notes](../../../docs/notes/fluid-gas-scenes.md) for the native samples, control volume and site import.
