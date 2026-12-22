# Explosion 3D

`explosion_3d` presents the shared dense 3D pyro solver as repeated fireball
impulses. It shares simulation, GPU resources, lighting, and raymarch rendering
with `fire_3d`, but fixes the app mode to explosion. The source model stages a
hot flash, an expanding smoke shell, and the buoyant plume that rises from the
injected heat and soot. The obstacle is disabled by default, but a configurable
ball obstacle can be enabled when the impulse should break around a solid shape.

The [Explosion 3D showcase](https://dev.byebyebryan.com/cubey/demos/simulation/explosion-3d/)
owns the visual overview; this guide covers native controls and capture recipes.

The showcase leads with two bursts at fixed 18:00 dusk. Its capture build
ends injection after the second burst and keeps stepping the smoke as it
rises. The separate [airflow cube study](../../../studies/explosion_3d/airflow_cube/README.md)
contains the matched dense, sparse, and active-tile views. See the
[soft dusk capture receipt](../../../site/media/receipts/explosion-3d-two-burst-dusk-20261221.json)
for the sky change and the [original recording](../../../site/media/receipts/explosion-3d-two-burst-dusk-20261202.json)
for the two-burst gate.

The shared atmosphere lights the volume and supplies the sky. Near the
horizon, the camera samples a little higher in the sky to soften the bright
band behind the rising smoke. Select **Rendering → Plain sky** or pass
`--pyro-plain-sky` to restore the original horizon under the same lighting.
Use `--pbr-environment-source static` for the legacy fixed-light fallback.

The shared Pyro3D presentation also accepts
`--terrain-heightfield <field-or-directory>`. Terrain restores the original
horizon and contributes HDR scene
color and depth before the explosion raymarch, so opaque terrain terminates the
volume correctly. Terrain requires the procedural atmosphere environment.

Useful controls:

- Left-drag: orbit camera.
- Mouse wheel: zoom.
- Space: pause or resume simulation.
- `R`: reset the volume.
- `D`: cycle smoke, density slice, and velocity debug views.
- Escape: close.
- The runtime UI groups simulation, source, explosion model, obstacle,
  environment, rendering, shadow, and diagnostics controls. The Rendering group
  owns the local presentation style: exposure bias, backdrop, rim/scatter, smoke
  warmth, and flame shaping.

The Explosion model group includes **Hot-smoke expansion**, a target fractional
volume growth rate per simulation second. It acts on soot as local flame fades
and weakens as the smoke cools or thins. The solver converts the rate to the
current flow grid's divergence units. Zero disables the effect. The existing
**Expansion** control shapes hot flame. Headless runs accept the same rate
through `--explosion-smoke-expansion`.

For domain studies, `--pyro-domain-width` accepts values from `1` through `1.5`
in `1/16` steps, plus the retained `2.125` case; this setting changes only X/Z
around the existing `(0.5, 0.5)` center. In the 1.0–1.5 study, grow the lateral
material grid by 8 cells per width step to retain 1/128 cell spacing (for
example, width `1.25` uses `160` cells). The separate
`--pyro-tall-domain` control sets Y to `2`. For a 2.125 × 2 × 2.125 domain with
isotropic smoke cells and half-resolution airflow, use
`--pyro-tall-domain --pyro-coarse-flow --pyro-domain-width 2.125 --grid-width 272 --grid-height 256 --grid-depth 272`.
Use `--pyro-optical-step` to set the same world-space sampling pitch for camera
and light rays during a comparison. `--pyro-no-lateral-render-fade` bypasses
lateral smoke fading in both passes while keeping the physical boundary
conditions.

Useful commands:

```bash
./build/dev/projects/fluid/explosion_3d/explosion_3d --frames 300 --width 1280 --height 720
./build/dev/projects/fluid/explosion_3d/explosion_3d --frames 300 --pyro-sources 9 --pyro-source-height 0.10 --pyro-source-radius 0.025 --explosion-interval 2.5 --explosion-duration 0.5 --explosion-boost 20
./build/dev/projects/fluid/explosion_3d/explosion_3d --frames 300 --pyro-obstacle-height 0.55 --pyro-obstacle-radius 0.18
./build/dev/projects/fluid/explosion_3d/explosion_3d --headless --debug-view velocity --frames 120 --width 640 --height 360 --output /tmp/cubey-explosion-3d-velocity.png
./build/dev/projects/fluid/explosion_3d/explosion_3d --headless --frames 120 --width 640 --height 360 --output /tmp/cubey-explosion-3d.png
./build/dev/projects/fluid/explosion_3d/explosion_3d --headless --capture video --frames 240 --fps 30 --capture-video-orbit-degrees 0 --capture-camera-distance 2.1 --output /tmp/cubey-explosion-3d.mp4
./build/dev/projects/fluid/explosion_3d/explosion_3d --headless --capture video --frames 240 --fps 30 --capture-video-orbit-degrees 0 --capture-camera-distance 2.1 --explosion-smoke-expansion 4.0 --output /tmp/cubey-explosion-3d-hot-smoke-expansion.mp4
./build/dev/projects/fluid/explosion_3d/explosion_3d --terrain-heightfield cache/terrain/sources/v1/default
```

Explosion 3D defaults to the refined optics and ray skipping evaluated on the
fitted two-burst shot. Refined optics matches the shadow grid to the material grid
and uses fixed steps of 1/256 world unit for camera rays and 1/96 for light rays.
The camera marches until transmittance drops below 0.0001 to reduce sky leakage
through dense smoke. With the atmosphere
backdrop, an obstacle-free scene, and a shadow refresh every frame, ray skipping
also avoids tracing shadows for texels outside the occupied material's
trilinear sampling footprint. Explicit shadow dimensions still take
precedence. Use `--shadow-steps 192` for finer light sampling,
`--no-pyro-ray-skipping` to disable empty-space skipping, or
`--no-explosion-refined-optics` to reproduce the legacy camera and shadow
settings. The same defaults apply to the GUI and headless capture.

For headless video, `--capture-video-orbit-degrees N` authors an eased bounded
move over the complete frame range; use `0` for a fixed camera or omit the
option to preserve the historical automatic orbit. `--capture-camera-distance`
overrides the absolute capture framing. These controls are owned by the shared
Pyro 3D project facade used by both Fire and Explosion.
