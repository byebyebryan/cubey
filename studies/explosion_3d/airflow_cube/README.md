# Explosion 3D airflow cube study

The two-burst shot uses a 2 × 2 × 2 airflow box, with X/Z in [−1, 1) and
Y in [0, 2). The blast is centered on X/Z = (0, 0). The cube gives the
sparse debug view a fixed outline for comparing empty space with the growing
airflow and material regions.

The [retained playback](playback/index.html) includes all three 720p clips
and individual MP4 downloads. The rendered clips use the same camera and
optics. The sparse debug camera pulls back to show the entire cube. Blue
shows active airflow tiles, amber shows active material tiles, and the pale
outline marks the full allocation. All three show the same 78 simulation
ticks at half speed. [Verified Starship playback](http://starship:8787/reports/374f1fad4c07bc994beb75e8318ac77262ade533f5f1596af8155526e439817d/)

## Results

| Candidate | Centered fit GPU p95 | Cube GPU p95 |
|---|---:|---:|
| Dense, 256 fine cells per unit | 17.62 ms | 18.91 ms |
| Sparse, 192 fine cells per unit | 27.06 ms | 30.11 ms |

The fitted airflow box measured 1.75 × 1.875 × 2.0. The cube adds 21.9%
airflow volume, with little visible change to the plumes. Material render
boxes keep their sizes. By tick 78 the cube activates 104,576 of 110,592
sparse airflow tiles, compared with 89,248 active tiles in the centered fit.
At tick 1 the cube has 12,288 active airflow tiles.

The timing rows report native headless GPU work before image readback, at
1280 × 720 on the RTX 5070 Ti. The two timed runs per candidate exclude the
first six ticks. Each native renderer contributes its own cost. The separate
solver scopes and the three-resolution results are in
[evidence.json](evidence.json). The common-optics sparse clip replays the
saved fields and retains over 99.999% of stored soot at every tick.

[Resolution grid](http://starship:8787/reports/a546270b584f097129f22cf12b8ae04a053c1edac96ef0491b09c291f0011eff/) ·
[Lateral refit](http://starship:8787/reports/4f37f14f16c10e2b5f37c744f896322e8f9e1495d024b96f6ddcd8383eb264fc/) ·
[Centered fit](http://starship:8787/reports/bcde2588f8337ac64edb5d680908f3ee494103f2d4264cdf13648e4571f3e130/) ·
[Cube debug and timings](http://starship:8787/reports/0d5757397de3df5c59df2c16bc326dcb6eb084cae7828ddfa2fc6170855053fa/)

## Local capture recipe

Playback and evidence are available from a fresh checkout. Building the native
capture requires the retained local studies under
`outputs/site/explosion-matrix-2026-12/` and
`outputs/site/explosion-cube-2026-12/`. The latter contains the cube Release
executables, native overlay sources, and archived field samples. Its
`derive_cube.py` adapts the previous centered build in the adjacent
`explosion-centered-2026-12/` directory. [The geometry patch](cube-geometry.patch)
records the exact box, slot and shadow grid changes. The [Pyro replay map](../../../docs/evidence/pyro-3d-2026-12/reproduction.md)
identifies the worktree pins and build inputs.

Run these commands from the repository root. The final three use a Python
environment with NumPy and Pillow.

```sh
rtk python3 studies/explosion_3d/airflow_cube/capture_motion.py build
rtk python3 studies/explosion_3d/airflow_cube/capture_motion.py preview
rtk python3 studies/explosion_3d/airflow_cube/capture_motion.py dense
rtk python3 studies/explosion_3d/airflow_cube/capture_motion.py sparse
rtk python3 studies/explosion_3d/airflow_cube/finish_motion.py prepare
rtk python3 studies/explosion_3d/airflow_cube/finish_motion.py replay
rtk python3 studies/explosion_3d/airflow_cube/finish_motion.py encode
```

The recipe writes to `outputs/site/explosion-cube-motion-replay-2026-12/`.
The sparse debug capture exports the fields at all 78 ticks, and its even
ticks must match the archived cube fields byte for byte. The dense capture
must match its archived native video. Staged fields and generated binaries
stay in the local study directories.
