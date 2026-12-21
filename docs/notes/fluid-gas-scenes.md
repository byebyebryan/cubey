# Smoke, fire and explosion recordings

The simulation gallery pairs two dimensions of each effect. Start with the films, then open the question beside one to follow the mechanism. The [lesson map](../../site/src/data/fluids.ts) keeps Flow, Curl, Buoyancy, Combustion and Expansion in one reading order. Viscosity and Flow in 3D are optional branches of Flow.

| Scene | What to inspect | Connection |
| --- | --- | --- |
| [Smoke 2D](../../projects/fluid/smoke_2d/README.md) | The two wakes meet and turn. Open the contact frame. | Follow a single rising plume in Flow. |
| [Smoke 3D](../../projects/fluid/smoke_3d/README.md) | Orbit the fold, then move a layer along one sightline. | Curl and the six-face study. |
| [Fire 2D](../../projects/fluid/fire_2d/README.md) | Compare unspent fuel, heat and the amount burned at cutoff. | Combustion and Buoyancy. |
| [Fire 3D](../../projects/fluid/fire_3d/README.md) | Two fuel feeds alternate in the Rolling study. | Compare the last hot curl with a continuously fed plume. |
| [Explosion 2D](../../projects/fluid/explosion_2d/README.md) | Watch the flash give way to rising smoke. Then isolate expansion in the arrow study. | Expansion and Buoyancy. |
| [Explosion 3D](../../projects/fluid/explosion_3d/README.md) | The second burst enters the wake of the first. | Look for expanding flow and rolls. |

The existing Fire 3D film uses the wide study. The dusk Explosion 3D film ends injection after two bursts and retains its separate daylight airflow study. Their capture settings and the single-plume lessons are unchanged. The new native targets use Cubey's Vulkan host. The browser teaching simulations and earlier motion sketches are separate producers.

## Reading the 2D backgrounds

Water's stripes make a small ripple visible. Each of the other 2D films uses a different reference. The display shaders read the simulated fields and leave them unchanged.

- **Bowed Plumes.** The navy disc shows through thin dye. Its edge disappears under the dense fold. Use the shorter edge of the render target to size the disc, since the square simulation grid can fill a wide window. Orbit and the single-plume lessons keep their own presentations.
- **Last flame.** Follow a blue slat above the burner. Two softened temperature differences, sampled at radii of 4.4 and 8.7 scene units, displace the background. This exaggerates heat shimmer. Cold regions can skip the extra reads using the existing glow field. The velocity arrows retain their plain background.
- **Rolling cap.** The gap above the low ridges widens as the cloud rises. A higher horizon crosses the folds and a second light competes with the flash. The landscape stays out of the velocity and comparison views.

For Smoke 2D, use the [native capture command](../../projects/fluid/smoke_2d/README.md#commands) with the release executable. The [Bowed Plumes receipt](../../site/media/receipts/smoke-2d-bowed-plumes.json) records the project file digests, compiled shaders, recording and delivery commands. Trim the first 36 of 255 frames and decode the poster from frame 121 of the film (native frame 157, zero-based). Keep the film at 30 fps. Regenerate the [hover clips](../../site/README.md) from the selected films.

## Record and check the three new scenes

Run from the repository root with the release toolchain, Vulkan validation, libav, Python 3.11+ and FFmpeg with libx264 and libwebp. Allow roughly 7 GiB for local raw fields. Use fresh output directories.

```sh
cmake --preset release
cmake --build build/release --target cubey_project_fire_2d cubey_project_explosion_2d cubey_project_smoke_3d
ctest --test-dir build/release -R '^(gas_2d_fields|smoke_3d_fields)$' --output-on-failure
python3 site/tools/capture-gas-scenes.py outputs/gas-native
python3 site/tools/prepare-gas-media.py outputs/gas-native outputs/gas-candidate
```

Inspect the candidate before installing. To refresh the checked-in web files, repeat the last command with a fresh output path and `--import-media`. Run `npm --prefix site run verify`. A normal site build needs only the selected web files and receipts.

The [capture script](../../site/tools/capture-gas-scenes.py) records the actual arguments, device, effective AA, executable digests, compiled shaders and raw field digests. The [receipt](../../site/media/receipts/gas-scenes.json) identifies the new native sources by the SHA-256 of their sorted file-to-digest map, encoded as compact JSON. The Git base is recorded separately. Full source identity also depends on the engine, toolchain and driver. Do not assume bitwise GPU agreement across devices.

The [preparation script](../../site/tools/prepare-gas-media.py) checks input identities and frame counts, composes matched crops in screen order and records all FFmpeg transforms. The gallery masters are 1920 × 1080 at 30 fps with direct rendering. All three web films use 1280 × 720 H.264. Field views have their own labeled scale and playback rate. The headless clock takes one solver step per frame at a model rate of 30 Hz. Pre-roll advances the state before the first recorded step. A frozen run holds the pre-roll step while the camera or slice moves.

| Movie | Steps, inclusive | Web frames | Web fps |
| --- | --- | ---: | ---: |
| Last flame | 66–254 | 189 | 30 |
| Fuel, temperature and burning | 165–255 | 91 | 15 |
| Rolling cap | 1–156 | 156 | 30 |
| Lift and expansion | 1–64 | 64 | 10 |
| Bowed Plumes in 3D | 28–189 | 162 | 24 |
| Orbit | 118 throughout | 121 | 24 |
| Layer scan | 118 throughout | 57 | 12 |

The smoke edit keeps all 162 frames and slows playback to 80%. Step 118 lands at film frame 90, or 3.75 seconds. The nine lesson stills come from this same film at steps 114–122. Timings in the native app use simulation time.

## Native checks and design decisions

- **Fire.** The first ignition-only trial lifted away and went dark by step 120, despite continuing fuel. Retaining up to 24% of the local reaction heat in a fixed burner plate keeps the base lit. The start supplies external heat only on step 1. A crossdraft of 1.25 makes the last curl easy to follow. Step 200 is the last feed. Peak fuel use per step falls from 0.1242 at step 200 to 0.01875 at step 240, while peak excess temperature is still 0.55268. Three independent field recordings have identical state digests at step 240. These are dimensionless simulation values.
- **Rolling cap.** The 2D film starts from one hot, smoke-bearing patch. At step n the expansion rate is `0.214 × exp(−0.064 × (n − 1)) × (1 − smoothstep(32, 49, n))`. A central push ends at step 31 and the uneven stirring ends at step 55. The glow decays with `exp(−2.38 × seconds)` while the heat and tracer continue to move. This is an authored flash with no fuel reaction or second burst. The gallery keeps the original `first-bloom` URL and media identifiers.
- **Motion check.** In the old film the abrupt cutoff reduced mean outward speed from 4.11 to 0.004 cells per step. Showing smoke sooner left the pause intact. With the tapered pulse, speed falls from 1.44 to 1.39 across steps 20 and 21. Mean radius grows from 56.18 to 71.10 cells by step 36. The [measurement](../../site/tools/gas_evidence.py) averages opposite face velocities, projects each onto the outward direction from the tracer centroid and takes a tracer-weighted mean. The radius uses the same weights. Both omit cells with tracer ≤ 0.0001. Read `samples.rollingCap` for the film.
- **Lift and expansion.** Both velocity recordings use `--comparison` and start in still air with identical heat and tracer. They omit the central push and stirring. Only the left recording uses `--no-expansion`. In the right recording the rate is 0.155 for 20 steps. At step 20, the 1023 × 511 interior grid requests a total outward flux of 3816.43830 cell areas per step. The boundary sum is 3816.43833, with maximum per-cell discrepancy 1.62 × 10⁻⁶. Step 21 requests zero. Its boundary sum is 6.84 × 10⁻⁵ and its maximum discrepancy is 1.90 × 10⁻⁷. These two readings in `samples.expansion` come from the right recording. Both profiles use a second pressure solve on the residual and omit shock physics.
- **Smoke.** Compare `flat-front` and `flat-side` to `offset-front` and `offset-side`. Both use step 118, 384 × 256 × 224 cells, pitch 6° and yaw 10° or 100°. The flat setup produces a paler contact region when seen from the side. Opposite offsets of 0.033 grid widths and inward aim keep an amber cap above the cyan fold. Both runs include the same brief, dye-free twist. Changing this impulse is independent of the confinement calculation.
- **Color.** The film, orbit and layer recordings have identical velocity, provisional velocity, dye and light digests at step 118. At zero-based pixel (407, 375) in the 1280 × 720 film, the shaded RGB sample is (111, 199, 204). The decoded slice changes from (43, 174, 190) to (196, 140, 73). The corresponding trilinear concentrations (amber, cyan) are (0.00157, 0.07258) and (0.08480, 0.00830). The [sampling code](../../site/tools/gas_evidence.py) uses the same camera basis, framing and pixel center as the renderer. The layer plane moves from +8 to −20 cells along the camera axis in half-cell increments.
- **Flow.** At (198, 149, 111), step 118, the four in-plane faces send 1.128906 cell volumes out per step. The depth pair brings 1.151367 in. The magnitude of the net imbalance falls from 0.899170 to 0.022461 after 26 weighted pressure passes and correction. The left and bottom components change sign during the nine steps. The cell was chosen to make all four outward arrows visible at once. Its locator and the color probe answer different questions and sample different positions.
- **Second volume.** Set depth offset and twist to zero and reduce the grid to 240 × 160 × 140. Both feeds have ended by step 128. Cell (123, 75, 34), away from the nozzles and edges, shows 0.718018 out and 0.719482 in. The imbalance falls from 0.287537 to 0.001465. These selected cells illustrate the operator. The [GPU field test](../../projects/fluid/tests/smoke_3d.py) also checks the sum of squared divergence over dye-bearing interior cells and compares a held frame with an independent run and a quarter turn.

### Field storage

Use `--dump-dir DIR --dump-first A --dump-last B` in headless mode. The endpoints are inclusive, with x varying fastest. Keep these large binary files outside Git.

- `grid-N.f32` is the 2D state, including the one-cell border. Each point stores heat, fuel, tracer, amount burned, lower x-face velocity, lower y-face velocity, requested divergence, and plate heat or pressure. Net outflow is `u(x+1) − u(x) + v(y+1) − v(y)`. The [2D GPU cases](../../projects/fluid/tests/gas_2d.py) also check cold fuel, a hot empty burner, a reacting cell, cutoff and deterministic replay.
- `velocity-N.f16` and `tentative-N.f16` store XYZ and padding after and before projection. The 3D stencil uses `v(p) − v(p−axis)` on each axis. The six signed values use positive for outflow. `dye-N.f16` contains amber and cyan, while `light-N.f16` contains integrated optical depth along the key and rim paths. The projection is approximate and uses different differences and boundaries from the 2D gas grid.

## GPU timings

The tables give median and 95th percentile GPU times in milliseconds on one GeForce RTX 5070 Ti with driver 620.85.02. Release builds rendered at 1280 × 720 with direct output, validation and field dumps disabled. Use `--print-frame-stats`. Simulation includes the 2D glow computation. Rendering includes the 3D light volume update when needed and the volume draw. A camera-only turn reuses the light volumes. These timestamp intervals exclude video encoding, file writes, presentation and CPU time.

For headless runs, set `--headless --capture video --fps 30 --frames 100 --width 1280 --height 720 --output FILE.mp4`. Advance one step per image after pre-roll, except on the frozen turn. Discard pre-roll and the first eight images, leaving 92 observations per active interval.

| Scene and grid option | Pre-roll | Simulation median / p95 | Rendering median / p95 |
| --- | ---: | ---: | ---: |
| Fire 2D `--grid-height 512` | 90 | 0.741 / 0.777 | 0.055 / 0.057 |
| Explosion 2D · Rolling cap `--grid-height 512` | 0 | 0.965 / 1.013 | 0.036 / 0.038 |
| Smoke 3D `--grid-width 240` | 72 | 1.508 / 1.534 | 0.640 / 0.668 |
| Smoke 3D `--grid-width 384` | 72 | 7.747 / 7.787 | 1.237 / 1.285 |
| Smoke 3D `--grid-width 384 --freeze --orbit 360` | 118 | Frozen | 0.999 / 1.086 |

The 2D rows show the second of three headless runs. Before adding the backdrops, the same second runs measured 0.018 ms for the median Fire draw and 0.025 ms for Explosion. The slats added 0.037 ms and the ridges added 0.011 ms on this device.

For windowed runs, use the default grid and `--frames 300 --width 1280 --height 720` in a virtual X11 display with immediate presentation. Omit the first five reported intervals of each kind. The 30 Hz clock can skip or group simulation updates. Each simulation sample covers one frame with work, so the two columns have different sample counts. Neither table measures display frame rate.

| Scene | Pre-roll | Simulation median / p95 (samples) | Rendering median / p95 (samples) |
| --- | ---: | ---: | ---: |
| Fire 2D | 72 | 0.178 / 0.192 (221) | 0.058 / 0.068 (293) |
| Explosion 2D · Rolling cap | 6 | 0.223 / 0.238 (222) | 0.062 / 0.070 (293) |
| Smoke 3D | 72 | 1.513 / 2.247 (173) | 0.607 / 0.664 (293) |

## Review a new build

1. Check the three windows with validation enabled separately from timing. Pause, change the view, step, resume, then reset. Four quarter turns of frozen Smoke 3D should return to the original image.
2. Under a nested site base, open Simulation and compare the two dimensions of each effect. Follow a film into a lesson, change chapter, then return to the original film. Check legacy links including the contact inspection and viscosity.
3. With keyboard and touch, step across 200 → 201 and 20 → 21. Confirm the aligned tracks change together. Turn the frozen volume, then move through its layers. Check the near cyan and far amber samples. Open Flow in 3D, reveal depth and compare the same cell over nine steps.
4. Check desktop and narrow layouts at 1440, 390 and 320 CSS pixels. With reduced motion, wait for a gesture before fetching film data. With scripts off, keep the native players, static evidence, section links and chapter navigation usable.
