# Explosion 2D · Rolling cap

Watch the top of the fireball. The flash fades as the smoke spreads, rolls over at the rim and rises.

Use the low ridges to judge how far the cloud rises. The ridges stay fixed behind Rolling cap. They have no effect on the flow and stay out of the comparison and diagnostic views.

## Try it

From a configured release build at the repository root, run

```sh
cmake --build build/release --target cubey_project_explosion_2d
./build/release/projects/fluid/explosion_2d/explosion_2d
```

Press Space to pause or resume. **Step** advances one update and holds. **Replay** repeats the run. D cycles through the rendered plume, heat, velocity, target divergence and measured divergence. Escape closes the window.

To reproduce the arrow study, select **Comparison** and press R to start from still air. Pause at step 20, then step once. Watch the arrows below the patch turn as the outward push ends. Press V to disable expansion and R to repeat with lift alone.

## One patch, two ways to drive it

The first step supplies heat and smoke tracer to a single patch with an irregular rim. There is no continuing source or second burst. In each expanding cell, the pressure solve aims for a net outflow proportional to the local tracer.

- **Rolling cap** starts with an expansion rate of 0.214 per step. It falls exponentially and tapers to zero by step 49. A brief push up the center and small uneven gusts help the top roll over. The glow fades on a shorter clock than the heat driving buoyancy, so the same hot cloud keeps rising after it goes dark. The renderer shades the moving tracer. There is no separate fuel or flame field in this scene.
- **Comparison** omits the push and gusts and uses the same lift in both runs. With expansion enabled, the rate is 0.155 per step through step 20 and zero from step 21. Disabling expansion leaves lift alone. The sharp switch makes it easy to see how pressure can balance flow through a cell while the air keeps moving.

V and `--no-expansion` affect only the requested outflow. In Rolling cap the extra push and gusts still act. For lift alone, run with `--comparison --no-expansion`.

Like [Fire 2D](../fire_2d/), this uses a rectangular open grid with centered scalars, lower-face velocity and zero exterior pressure. The solver subtracts the target from the tentative net outflow, solves the five-point Poisson equation by sine transforms and corrects the velocities. A second solve on the residual reduces floating-point error. The escaping flow crosses the open edges of the domain. This is a visual expansion model. It omits shock propagation and compressible gas dynamics.

## Record the film and the comparison

```sh
./build/release/projects/fluid/explosion_2d/explosion_2d --headless --grid-height 512 \
  --frames 156 --fps 30 --width 1920 --height 1080 --capture video --output /tmp/cap.mp4
./build/release/projects/fluid/explosion_2d/explosion_2d --headless --grid-height 512 \
  --comparison --frames 64 --fps 10 --width 1280 --height 720 --debug-view velocity \
  --capture video --output /tmp/pulse.mp4
./build/release/projects/fluid/explosion_2d/explosion_2d --headless --grid-height 512 \
  --comparison --frames 64 --fps 10 --width 1280 --height 720 --debug-view velocity \
  --no-expansion --capture video --output /tmp/lift.mp4
```

Each frame shows one simulation update. The film plays at 30 Hz and the two velocity recordings play at one-third speed. All three use a 1023 × 511 interior grid. The window defaults to 511 × 255 cells. Video output needs libav. The other field views are `--debug-view heat`, `target` and `divergence`.

The [field tests](../tests/gas_2d.py) check the common starting material, both expansion schedules, boundary flux and replay. See the [capture notes](../../../docs/notes/fluid-gas-scenes.md) for raw fields and the site import.
