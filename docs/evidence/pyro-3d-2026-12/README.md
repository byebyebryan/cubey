# Pyro 3D checkpoint

December 1, 2026 · Fire 3D, Explosion 3D, and the shared Pyro foundation

The first question was how to give smoke room to rise and spread without paying
for an oversized dense box. The work produced two viable paths. A fitted dense
domain is useful for a known scene and an interactive demo. World-addressed
bricks are useful for inspecting and simulating activity beyond a fixed box.
Their cost still depends heavily on how far the airflow spreads, how the solver
reads neighboring cells, and how the renderer samples density.

[Browser checkpoint](http://starship:8787/reports/eccb0fe29e1f31f6b01f7ce27735991a509bf6c6ed04b67e1c10083e2039cb71/) ·
[Experiment ledger](experiments.md) · [Evidence and replay map](reproduction.md) ·
[Fire capture history](../../../projects/fluid/fire_3d/docs/showcase-history.md) ·
[Shared fluid architecture](../../architecture/fluid-simulation.md)

## Where the demos stand

| Area | Source state at the checkpoint | Candidate supported by the studies |
|---|---|---|
| Fire 3D | Dense Rolling burner. The site capture recipe uses an open-top 256 × 512 × 256 material grid, half-resolution airflow, empty-space skipping, local firelight and fixed 18:00 lighting. Classic, Rolling, Compact Draft, and spiral variants are native presets. The headless coarse-flow study can widen the air box independently in X/Z. | Keep the wide Rolling Fire shape. Use 192 material cells per world unit as the quality-oriented dense live candidate. Use corrected sparse 128 as the interactive candidate for showing how the active chunks change. |
| Explosion 3D | Dense native app. Local main enables refined smoke optics and ray skipping by default, including in headless capture. Opt-in controls cover wider boxes, optical pitch, lateral fade, and hot-smoke expansion. | Keep the two-burst scene for visual review. Use a fitted dense domain with separate airflow margin for the capture candidate. Maintain sparse as a way to measure expansion and inspect the wake. Fresh live results for this scene are still needed. |
| Shared Pyro | Both projects share solver, combustion, resources, the volume renderer and atmosphere. Studies for CPU scheduling and the dedicated predictor are committed on local main. | The generalized independently fitted dense domains and exact work skips have dedicated feature-branch commits. World-brick execution, GPU planning, and the recent Fire shadow and resolution experiments are retained at different development stages. See the replay map for their source boundaries. |

[Fire native guide](../../../projects/fluid/fire_3d/README.md) ·
[Explosion native guide](../../../projects/fluid/explosion_3d/README.md)

## Rolling Fire performance and image quality

The wide turned-feed scene spans 1.5 × 2.5 × 1.5 world units at all three
resolutions. Airflow runs at half material resolution on each axis. These are
native 1280 × 720 X11 runs on an RTX 5070 Ti with a fixed 96 × 160 × 96 shadow
lattice. FPS is derived from mean frame time. Frame p95 and mean GPU solve
are separate measurements.

| Material cells per world unit | Material grid | Dense FPS / frame p95 | Sparse FPS / frame p95 | Mean dense / sparse GPU solve |
|---:|---:|---:|---:|---:|
| 256 | 384 × 640 × 384 | 26.3 / 39.8 ms | 16.7 / 67.4 ms | 16.04 / 32.20 ms |
| 192 | 288 × 480 × 288 | 37.1 / 27.9 ms | 25.6 / 44.6 ms | 6.72 / 13.95 ms |
| 128 | 192 × 320 × 192 | 47.1 / 21.9 ms | 36.7 / 28.5 ms | 1.93 / 4.53 ms |

The 192 and 128 sparse figures come from the corrected stencil-scale runs.
The 256 stencil scale was already correct. The dense and sparse paths used
different native optics. This comparison measures the experience of running
each app and helps locate the remaining cost. The controlled solver and shadow
tests in the ledger isolate individual mechanisms.

Dense 192 retains appreciably more folds and wisps than 128, with a 27.9 ms
frame p95 on the measured machine. Corrected sparse 128 has similar whole-frame
timing and softer smoke. Sparse 192 preserves more detail at roughly 39 ms mean
frame time. The six-way video predates the low-resolution sparse fix. The
shared-light stills and the separate correction report show why early sparse
shots were thinner.

[Dense motion and resolution](http://starship:8787/reports/fe017214c9ec44d78d14192469a10e20778a6bb5739eb0320abc6016578d5d14/) ·
[Original native matrix and timing](http://starship:8787/reports/796ae7d7ba3d0483a64280f1ee7d3c1e75c0146f19a470e1328069e7f0a0435d/) ·
[Corrected sparse results](http://starship:8787/reports/522c4a4e8f10b76af2895dc6da3feb86c1caf5c1461c5d045163e99dd3b7db91/)

## Conclusions worth carrying forward

Cubey is a graphics playground. A capability can be worth exposing because its
behavior is interesting to inspect, even when the dense path is still the
better default for a particular shot. Make the cost and current bounds
visible in the sparse mode. Optimize for convincing motion and a practical
frame budget, with room to trade small-scale detail for the larger shape.

1. **Fit visible material and moving air independently.** An unbounded or
   roomy prepass can show where smoke actually travels. Fit from meaningful
   channel thresholds and synchronized rendered views. Then add enough room
   for the wake, pressure projection, and advection. The acceptable margin is
   scene- and boundary-dependent. A ratio alone misses off-center plumes and
   asymmetry between axes.
2. **Measure activity, allocation, and work separately.** The widest visible
   plume can occupy a modest fraction of the air solve. Grouping activity into
   larger blocks saves planning and can improve data access, but wakes more
   cells. A preallocated atlas can skip compute for dormant regions while still
   reserving their storage. Signed world addressing, a reclaimable physical
   pool, and the airflow volume policy each need their own evidence.
3. **Treat debug views as part of the feature.** Show material channels,
   airflow activity, allocation, and rendered output from the same tick and
   scene identity. Pair frontal playback with a top view when checking lateral
   cutoff. A trace soot envelope can look large while staying faint in the
   shaded image, and some earlier Rolling labels used different fixtures.
4. **Preserve experiment boundaries.** An adaptive run rebuilds activity from
   its own fields. A replay uses stored activity and removes parts of that
   control loop. A native window includes rendering and host service. Record
   which one ran, which stage a timer covers, and whether the host qualified as
   quiet. Test field parity before crediting a timing improvement.
5. **Optimize the hot path that actually owns the cost.** GPU activation
   removed a CPU stall. Contiguous density had a large effect on shadow rays.
   Hardware interpolation and more regular dispatch had smaller or negative
   effects in the solver. The profiling record can direct follow-up work
   without repeating those experiments.

## What remains open

- Integrate the corrected sparse scale and the most useful visualization into
  a native Fire build. Check sparse 128 and dense 192 with the same optics,
  camera, source clock and world scale. Exercise reset, dormant/entrant bricks,
  source controls and a sustained burn before reviewing a new demo default.
- Measure Explosion live again with the current optics, a bounded dense frame
  of reference, and its actual two-burst settings. Include wake coverage and
  parameter changes when judging fit and portability.
- Keep wider/signed-volume modes as a development and authoring tool while
  measuring allocation, active airflow work and boundary behavior independently.
  The bounded Fire result leaves open efficient expansion, rebasing, and how
  much air can sleep without a visible or numerical discontinuity.
- Share low-level coordinate, neighborhood, lifecycle, and diagnostics
  contracts where consumers agree. Pyro's coupled fields, wake, pressure,
  and reset policy remain solver-specific. Cross-consumer adoption by SDF and
  3D water needs its own design and evidence.

The candidate modes above are checkpoint recommendations. The recipe for the
existing site capture and the latest native experiments are different
artifacts. Source pins, frozen evidence, and remaining replay prerequisites
are recorded in the [replay map](reproduction.md).
