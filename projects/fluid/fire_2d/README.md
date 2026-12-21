# Fire 2D · Last flame

A crossdraft catches the hot gas above a burner. Watch the foot of the flame at step 200, then follow the last hot curl as it leaves the plate. This native Vulkan scene uses a simplified ignition and fuel model.

Pick a blue slat just above the flame. Its edge shimmers where temperature changes sharply across nearby cells. The renderer exaggerates this effect by shifting the background sample. The slats stay fixed, and the diagnostic views show the fields without the shimmer.

## Try it

From a configured release build at the repository root, run

```sh
cmake --build build/release --target cubey_project_fire_2d
./build/release/projects/fluid/fire_2d/fire_2d
```

Space pauses or resumes. Use **Step** to advance one update and hold, **Replay** to repeat the run and R to restart with the current settings. V toggles the fuel supply. Set **Last feed** to zero to keep feeding. The draft slider changes the imposed horizontal wind above the burner. Escape closes the window.

D cycles through the rendered flame, remaining fuel, excess temperature, fuel consumed this step and velocity. Use `--debug-view fuel`, `heat`, `burn` or `velocity` to choose a field at startup. Compare `--no-ignite` (cold fuel), `--no-feed` (hot empty burner), `--cutoff 0` (continuous fuel) and `--draft 0` (still surroundings).

## What keeps it lit?

The plate gets one external heat input at startup. Once the gas and plate near a fuel cell are warm enough, the reaction consumes 9.2% of the available fuel on that step. The gas heats up and the plate stores part of the released heat. This lets the burner ignite incoming fuel as the previous hot gas rises. With the feed closed, remaining fuel can still burn. The display colors are illustrative, with temperature relative to ambient in simulation units.

The [shared 2D solver](../sim/gas_2d/) stores material at cell centers and velocities on lower faces. It transports velocity and material, limits a return-trip correction on material, adds confinement and forces, then solves for pressure with zero net outflow per cell. A sine transform diagonalizes the five-point pressure operator with zero exterior pressure. This open grid has 511 × 255 interior cells by default, or 1023 × 511 with `--grid-height 512`.

## Reproduce the view

```sh
./build/release/projects/fluid/fire_2d/fire_2d --headless --grid-height 512 \
  --draft 1.25 --cutoff 200 --pre-roll 65 --frames 189 --fps 30 \
  --width 1920 --height 1080 --capture video --output /tmp/last-flame.mp4
```

The interactive clock runs at 30 steps per second. Headless recording takes one step per frame after pre-roll. The inspection films use pre-roll 164, 91 frames and 15 fps to show steps 165–255 at half speed. The first step with no new fuel is 201. Video output needs libav.

The [field tests](../tests/gas_2d.py) check the fuel budget, heat storage, cutoff, open-boundary flux and repeatability. See the [capture notes](../../../docs/notes/fluid-gas-scenes.md) for raw fields, replay settings and the site import.
