# Explosion 2D · First bloom

Watch the lower edge of a hot patch move down before the plume rises. Repeat the run with expansion off to isolate what buoyancy does on its own.

## Try it

From a configured release build at the repository root, run

```sh
cmake --build build/release --target cubey_project_explosion_2d
./build/release/projects/fluid/explosion_2d/explosion_2d
```

Press V to toggle expansion, then R to repeat the same warm start. Space pauses or resumes. Use **Step** to advance one update and hold, **Replay** to repeat the run and Escape to close the window. D cycles through the rendered plume, heat, velocity, target divergence and measured divergence. The matching command-line views are `heat`, `velocity`, `target` and `divergence`.

## One pulse

The first step creates a warm patch with an irregular rim in still air. There is no injected momentum, continuing heat source or second burst. Lift acts in both runs. For the first 20 steps the expansion run requests local net outflow of 0.155 times the transported tracer. At step 21 the target becomes zero everywhere. The pressure correction can leave substantial velocity through a cell while balancing what enters and leaves it.

Like [Fire 2D](../fire_2d/), this uses a rectangular open grid with centered scalars, lower-face velocity and zero exterior pressure. The solver subtracts the target from the tentative net outflow, solves the five-point Poisson equation by sine transforms and corrects the velocities. A second solve on the residual reduces floating-point error. The escaping flow crosses the open edges of the domain. This is a visual expansion model. It omits shock propagation and compressible gas dynamics.

## Reproduce the comparison

```sh
./build/release/projects/fluid/explosion_2d/explosion_2d --headless --grid-height 512 \
  --frames 64 --fps 10 --width 1280 --height 720 --debug-view velocity \
  --capture video --output /tmp/pulse.mp4
./build/release/projects/fluid/explosion_2d/explosion_2d --headless --grid-height 512 \
  --frames 64 --fps 10 --width 1280 --height 720 --debug-view velocity \
  --no-expansion --capture video --output /tmp/lift.mp4
```

Each movie shows one update per frame at one-third of the 30 Hz simulation rate. The gallery master uses 156 steps at 30 fps, 1920 × 1080 pixels and the same 1023 × 511 interior grid. The window defaults to 511 × 255 cells. Video output needs libav.

The [field tests](../tests/gas_2d.py) compare initial material, requested and measured outflow, boundary flux and the first step after release. See the [capture notes](../../../docs/notes/fluid-gas-scenes.md) for raw fields and the site import.
