# Smoke 2D

`smoke_2d` is Cubey's first project target. It is a compact GPU dye-and-velocity
fluid simulation used to exercise the project/runtime boundary before moving to
larger simulation work.

The [Smoke 2D showcase](https://dev.byebyebryan.com/cubey/demos/simulation/bowed-plumes/)
opens on Bowed Plumes. The [Flow lesson](https://dev.byebyebryan.com/cubey/lessons/fluids/flow/)
uses a single rising plume. This guide covers native behavior and reproduction.

The project is intentionally more substantial than an example, but it still owns
its simulation policy locally. Cubey provides the Vulkan/runtime pieces; this
project owns the field layout, compute passes, interaction model, render modes,
and tuning.

This README is the current design note for `smoke_2d`. Older checkpoint notes
are archived in [`HISTORY.md`](HISTORY.md). Cross-project runtime decisions
still belong under `docs/`.
The broader fluid technique map lives in
[`docs/architecture/fluid-simulation.md`](../../../docs/architecture/fluid-simulation.md).

## Current Status

Implemented:

- Windowed mode plus deterministic headless PNG and optional MP4 capture modes.
- Configurable GPU storage-buffer grid for dye and velocity.
- A choreographed Bowed Plumes scene and configurable orbiting dye/force injectors.
- MacCormack advection with local clamping and fade.
- Curl, vorticity confinement, divergence, Jacobi or red-black Gauss-Seidel
  pressure solve, and pressure-gradient projection.
- Fullscreen rendering with dye, velocity, divergence, pressure, speed,
  and vorticity debug views.
- Per-pass GPU timings in the live UI and profile recorder, plus opt-in
  headless field diagnostics.
- Integration with `cubey::host::WindowedHost`, `cubey::host::HeadlessPngHost`, and
  `cubey::ProjectRuntimeAdapter`.
- Shared render-graph declaration for the coarse simulation-to-render boundary;
  solver-internal barriers and simulation policy remain project-owned.

Deferred:

- A reusable simulation abstraction.
- A general simulation framework or editor/scene system beyond the current
  coarse render-graph integration.
- Editor-style UI beyond the compact live-tuning panel.
- External asset loading.

## Controls

- Space: pause or resume simulation.
- `R`: clear the simulation fields and restart the current scene.
- `D`: cycle dye, velocity, divergence, pressure, speed, and vorticity views.
- Escape: close the window.

The windowed build also exposes a small debug UI for live demo tuning: pause,
reset, debug view, pressure solver/iterations, advection and cleanup tuning,
vorticity, decay, and GPU timings. The orbit scene also exposes injector tuning.

## Runtime Shape

The default solver grid is `1024x1024`. Override it with `--grid-width` and
`--grid-height` when comparing quality or performance. The default scene,
`--smoke-scene bowed-plumes`, sends an amber and a cyan wake toward each other.
A short dye-free rotational impulse turns the flow at contact. The dye then
coasts and fades. Replay with `R` or **Reset**. Pause holds the fields and scene
clock, and resetting while paused clears them until you resume.

Follow the edge of the navy disc. You can see it through the thin tails,
then it disappears under the dense fold. The renderer uses the strongest
dye channel to set opacity against the disc and paper. The disc stays round
when the window changes shape. It appears only in the Bowed Plumes dye view.
Orbit and the diagnostic fields keep their plain backgrounds.

The scene's choreography runs on simulated time. Its cues use the timing of
the 30 fps capture, with each video frame integrating one 1/60-second solver
step. The windowed scene advances with the time the solver integrates, so
wall-clock timing depends on frame cadence.

Choose `--smoke-scene orbit` to run the continuous procedural study. It starts
with five injectors, and `--smoke-injectors` accepts `1` to `16` to spread
sources around the hue wheel. Without an explicit scene, any injector tuning
option selects orbit for compatibility with existing recipes. Orbit accepts
configurable radius, radius spread, signed angular speed, angular speed spread,
and phase spread. Use `--smoke-injector-orbit-radius`,
`--smoke-injector-orbit-radius-spread`, `--smoke-injector-orbit-angular-speed`,
`--smoke-injector-orbit-angular-speed-spread`, `--smoke-injector-orbit-phase-spread`,
`--smoke-injector-force`, `--smoke-injector-propulsion`, and
`--smoke-injector-radius` to tune that scene. Solver tuning for both scenes uses
`--smoke-pressure-solver jacobi|rbgs`, `--smoke-pressure-iterations`, `--smoke-dye-decay`,
`--smoke-velocity-decay`, and `--smoke-vorticity`.
Use `--debug-view dye|velocity|divergence|pressure|speed|vorticity` to
start windowed or headless runs in a diagnostic view.
Use `--headless --profile-output NAME --profile-diagnostics` to add aggregate
dye, velocity, divergence, and curl metrics to the profile CSV/trace artifacts.

```text
field A -> advect predict -> field temp
field A + field temp -> MacCormack correction/clamp/fade -> field B
field B -> inject fresh dye/force -> field A
field A -> curl -> vorticity confinement -> field A
field A -> divergence + pressure reset
pressure A/B -> Jacobi iterations, or pressure A -> red/black Gauss-Seidel
field A + pressure -> subtract gradient in place
field A -> fullscreen render or headless capture
```

Each field cell stores dye and velocity. Divergence and pressure are separate
scalar buffers so pressure-solve details can evolve without changing the main
field layout.

## Technique Direction

`smoke_2d` should stay the incompressible grid-fluid lab. It is the right place
to improve the classic GPU Gems / Stable Fluids style solver, but it should not
become the general answer to all water simulation.

Near-term improvements worth trying:

- Pressure solver upgrades beyond the current Jacobi/RBGS paths: conjugate
  gradient, SOR tuning, or later multigrid.
- Richer injectors, turbulence/detail synthesis, and more deliberate smoke or
  dye shading.

Related techniques and separate experiment boundaries:

- 2D level-set liquid: signed distance field plus marching-squares surface,
  useful for free-surface blobs and sloshing in cross-section.
- Particle level set: level set corrected by marker particles to reduce mass
  loss.
- Volume of fluid: better mass conservation than pure level set, with a more
  awkward interface reconstruction path.
- 2D PIC/FLIP/APIC: already implemented in [Water 2D](../water_2d/README.md),
  with a 3D tank counterpart in [Water 3D](../water_3d/README.md). Free-surface
  liquid work belongs in those projects rather than a second smoke solver mode.
- Lattice Boltzmann: useful for flow-around-obstacle experiments, less directly
  aligned with free-surface water.
- Reaction, buoyancy, or combustion: further 2D experiments remain possible;
  [Fire 3D](../fire_3d/README.md) and [Explosion 3D](../explosion_3d/README.md)
  already host the shared dense 3D pyro baseline.

Level-set water should be treated as a distinct mode or later project slice, not
as a tiny tweak to the current dye solver:

```text
velocity grid
signed distance field phi
phi < 0 = liquid
phi > 0 = air
advect phi by velocity
solve pressure only in liquid cells
use a free-surface pressure boundary near phi = 0
render phi = 0 with marching squares
```

Scaling guidance:

- `smoke_2d` is useful for solver learning, diagnostics, and stylized
  smoke/dye/liquid cross-sections.
- [Terrain Water](../../terrain_water/README.md) owns the prepared external
  terrain-water demo. [Fluid 2.5D](../fluid_25d/README.md) retains builtin
  shallow-water experiments and numerical diagnostics.
- A future sparse 3D gas/smoke project is the better path for a modernized
  GPU-Gems-style volumetric demo.

## Commands

```bash
./build/dev/projects/fluid/smoke_2d/smoke_2d --require-validation --frames 300 --width 1280 --height 720
./build/dev/projects/fluid/smoke_2d/smoke_2d --frames 300 --print-frame-stats --grid-width 512 --grid-height 512 --width 1280 --height 720
./build/dev/projects/fluid/smoke_2d/smoke_2d --frames 300 --smoke-pressure-iterations 48 --smoke-dye-decay 0.985 --smoke-velocity-decay 0.991 --smoke-injector-radius 0.041 --smoke-vorticity 24 --width 1280 --height 720
./build/dev/projects/fluid/smoke_2d/smoke_2d --frames 300 --smoke-pressure-solver rbgs --smoke-pressure-iterations 24 --width 1280 --height 720
./build/dev/projects/fluid/smoke_2d/smoke_2d --frames 300 --smoke-injectors 8 --smoke-injector-force 7.5 --smoke-injector-propulsion 1.4 --width 1280 --height 720
./build/dev/projects/fluid/smoke_2d/smoke_2d --frames 300 --smoke-injectors 8 \
    --smoke-injector-orbit-radius 0.25 --smoke-injector-orbit-radius-spread 0.24 \
    --smoke-injector-orbit-angular-speed 0.0 --smoke-injector-orbit-angular-speed-spread 1.2 \
    --smoke-injector-orbit-phase-spread 1.0 \
    --width 1280 --height 720
./build/dev/projects/fluid/smoke_2d/smoke_2d --headless --require-validation --frames 120 --width 640 --height 360 --output /tmp/cubey-smoke-2d.png
./build/dev/projects/fluid/smoke_2d/smoke_2d --headless --frames 120 --profile-output smoke-2d --profile-diagnostics --output /tmp/cubey-smoke-2d.png
./build/dev/projects/fluid/smoke_2d/smoke_2d --headless --capture video --frames 180 --fps 60 --width 1280 --height 720 --output /tmp/cubey-smoke-2d.mp4
./build/dev/projects/fluid/smoke_2d/smoke_2d --smoke-scene bowed-plumes --headless --capture video --frames 255 --fps 30 --width 1920 --height 1080 --require-validation --anti-aliasing off --output /tmp/cubey-bowed-plumes.mp4
```

## Next Slices

- Compare Jacobi and RBGS with diagnostics before adding CG/SOR/multigrid.
- Keep `smoke_2d` focused on smoke/dye; use the existing Water projects for
  free-surface liquid experiments.
- Extend the existing runtime panel when a selected solver experiment needs
  another control or diagnostic.
- Revisit reusable helpers when buffer ping-pong descriptors, fixed-step
  simulation orchestration, or capture/readback polling have a clear shared
  contract across the fluid projects.
