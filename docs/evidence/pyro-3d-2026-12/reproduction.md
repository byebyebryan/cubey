# Pyro 3D retained evidence and replay map

Return to the [checkpoint](README.md) or [experiment ledger](experiments.md).

## Source pins

| State | Pin and scope |
|---|---|
| Site Fire capture recipe | `3141247bba186b2a4b256e764d56cc245675c1a8` records the Rolling burner video. `f4f39bc7` changes its poster to frame 188. [Published recipe and comparison history](../../../projects/fluid/fire_3d/docs/showcase-history.md) |
| Local main at checkpoint intake | `c06d6a358d08b55d6b59e803bde8fbcb417200a3`. Includes refined Explosion optics enabled at `0059100322cc0c49e572112ec2d659a3d7d3d17f` and both retained study packages below. At checkpoint intake, `main` was five commits ahead of its local `origin/main` reference. |
| Dense controls on main | `037b72e0f7b37f149e13c66bf530616c5a0436af`. Retains the headless Fire airflow-width study and the Explosion domain-width, optical-pitch, lateral-fade, and hot-smoke controls. The generalized fits and sparse prototypes have separate source pins. |
| Fitted dense work | `82c02a7a926af238866e6ef64f8303fc30db9947` adds separate domains. `f9a17efca39638a595100560ba1e83af2e841d7a` retains the exact empty correction option and `c7c1c9fc72275578c4a2fd1278f55d72cb447e7b` the exact emitter-tail shortcut. Retained on `pyro-exact-combustion` in the sibling `cubey-pyro-dense-domains` worktree. |
| World-brick mode | `153428777c75e7ce740bc39180bd75b3156c5b11` adds native Explosion mode on the sparse branches, including the existing signed-key topology, solver and diagnostics. It is the parent pin for the later ignored experiments, which also depend on worktree-local edits, generated shaders and fixtures. |

The [artifact manifest](artifact-manifest.json) records byte counts, SHA-256
and original locations for the copied measurements. It also indexes two local
recovery patches under `outputs/site/pyro-checkpoint-2026-12/recovery/`. One
captures the pre-existing Fire/Explosion/shared Pyro edits in `cubey`. The
other captures the modified and untracked Pyro and timestamp sources in
`cubey-pyro-gpu-activation`. Each patch was applied to a temporary index at
its base commit and the resulting file bytes were compared with the workspace.
These are recovery artifacts for the corresponding worktree, with base pins
and per-file hashes in the manifest.

The same local directory holds `rolling-replay-inputs.tar.gz`. It retains the
Rolling source generators, generated shader banks, compact manifests, and
exact 660-tick adaptive mask used by the solver replay, with the two worktree
layouts intact. Every archive member was checked against the original file.
The archive supports recovery of those inputs. The existing native Release
build, link objects, platform libraries, and recipe-specific field dumps or
render outputs are still needed for some complete replays.

## Numerical evidence in this packet

| Evidence | Contents |
|---|---|
| [Native resolution measurements](measurements/native-resolution.json) | Dense window results at all three pitches. Sparse 192/128 in this original record are superseded; sparse 256 provides the full-resolution control. |
| [Stencil fields](measurements/stencil-fields.json) and [corrected native timings](measurements/stencil-timings.json) | Channel readbacks at ticks 1, 8, 60, 180 and 300 with the old and corrected scale, and the separate native timing arms with active material counts and host-quiet qualification. |
| [Equal-work shadow and solver](measurements/equal-work.json) and [stage CSV](measurements/equal-work-stages.csv) | Frozen shadow arms including copy cost, parity, repeat ordering, GPU stage summaries and live follow-up. Reports the headless dispatch comparison independently of native dense. |
| [Live Rolling Fire](measurements/live-rolling.json) | Adaptive and replay scope, coverage, qualification and native window results, with actual framebuffer geometry. |
| [GPU activation](measurements/gpu-activation.json), [transport seams](measurements/transport-seams.json), and [Jacobi seams](measurements/jacobi-seams.json) | Headless fixed and adaptive comparisons, replay masks and timings, parity, and shared-memory variants. |
| [Fit pilot](measurements/fitted-domain-pilot.json), [independent dense domains](measurements/dense-domain-analysis.json), and [exact emitter tails](measurements/dense-gaussian-tails.json) | Fit geometry and qualification receipts, archived pilot comparisons, fixed-input oracles, and retained solver timings on the independent-domain branch. |
| [Single burst](measurements/explosion-single-burst.json), [coarse cap](measurements/explosion-coarse-cap.json), and [front-lit Explosion](measurements/explosion-front-lit.json) | Cost of the second burst, coarse shape and replay checks, and the lit-face shadow ablations. |

These records preserve the measurements and their provenance. The original
field dumps, images, videos, compiler outputs and OS/GPU telemetry logs are
much larger. The next table identifies the retained local run directories
and Starship reports. A native replay still needs its original worktree,
scripts or generated source, shader inputs, and build/runtime environment.

## Run and capture entry points

Run commands from the owning worktree with the stated base and local inputs.
Use a new run identifier and save the exact argv, actual framebuffer size,
device, declared optics, GPU stage scopes and quiet-host evidence for a rerun.
Keep synchronization/parity checks separate from performance samples.

| Study | Retained recipe and prerequisites |
|---|---|
| Explosion CPU scheduling | [Tracked CPU replay](../../../studies/explosion_3d/sparse_cpu/README.md) includes portable parity checks, archived results and the commands for the Vulkan lane. The Vulkan lane also uses the local `outputs/site/explosion-sparse-first-pass/` and `outputs/site/explosion-world-material/` fixtures. |
| Rolling dedicated predictor | [Tracked predictor study](../../../studies/fire_3d/dedicated_predictor/README.md) includes the patch, preparation, audit and results. Its Vulkan replay also needs the earlier GPU-activation worktree banks, masks and compiled Release objects. |
| Independent dense domains | Main checkout's `outputs/site/pyro-dense-domains-qualification/README.md` and `qualify.py`. The clean baseline is `00591003`. The fitted candidate resolves `rolling-roomy` or `two-burst-fit` on `pyro-exact-combustion`. `qualify.py plan` lists recipes without a GPU run. [Qualification](http://starship:8787/reports/bcb6ea9d776d4dacb6a4129c4892b60db14e8b21324d930ee8170ce6b2d22068/) |
| Live activation and window | GPU-activation checkout's `outputs/gpu-activation-bench/` and `outputs/pyro-live-rolling-study/`. The latter provides `run_live.py` and `window/run_window.py`, with the window contract in `window/README.md`. The schedule capture can feed a replay, and the live lane computes its own masks. [Native live benchmark](http://starship:8787/reports/46cc71f507b11284dc0f67b8b6901274b3f4352ee642a7d44e06bdbb9234189e/) |
| Equal-work shadow and dispatch | GPU-activation checkout's `outputs/pyro-equal-work/`. Shadow uses `shadow/build_native.py`, `build_shaders.py`, `run.py`, `compare.py` and `measure_live.py`. Solver uses `solver/METHODS.md`, `build_equal.py`, `run_equal.py` and `summarize.py`. The solver's captured 660-tick adaptive masks have SHA-256 `64e1e127f842fce4d6babfd5859a0cfe79ddf86fb83caf377f637ce9f7644766`. [Equal-work results](http://starship:8787/reports/d03b28c3dc1693af21ed8d31aca4ec63736bb1544b62a7b8772de8207660321c/) |
| Coarse and fitted Explosion | Main checkout's `outputs/site/explosion-resolution-shape/`, `explosion-coarse-cap/`, `explosion-single-burst/`, `explosion-independent-fit/`, `pyro-dense-fit-pilot/`, and `explosion-shadow-study/` contain recipes, captures, results, and relevant shader controls. The earlier coarse replays and the latter fitted native captures use different run clocks and executables. [Coarse cap](http://starship:8787/reports/14a3dcd76a2314899ce9b74f69ac6ab5e80fa152bdc04c731e5bf11fa5514183/) · [Dense fit](http://starship:8787/reports/45af86f08bf44b60519faab031afea919c94ef5f107383583de33e4629710bf3/) |
| Two-burst airflow cube | The [tracked cube study](../../../studies/explosion_3d/airflow_cube/README.md) retains the resolution and fit measurements, capture recipe, and dense, sparse and sparse-debug clips. Native reproduction uses the retained matrix and cube Release inputs. |
| Wide Fire resolution and matched light | GPU-activation checkout's `outputs/pyro-resolution-matrix/`. `build.py` uses `outputs/pyro-sparse-128/` to generate the pitch-specific sparse executables. `run.py` measures native windows and captures videos. `matched-light/sparse_snapshots.py` and `render.py` align material readbacks and render them through the same optics. The wide dense producer is `cubey-pyro-rolling-sustained/outputs/rolling-retune/resolution/compare.py` with the rectangular-grid build and `rolling-dense-render-baseline/` objects. [Resolution footage](http://starship:8787/reports/796ae7d7ba3d0483a64280f1ee7d3c1e75c0146f19a470e1328069e7f0a0435d/) · [Matched light](http://starship:8787/reports/2f95a662f291f486c16acea5908d1dd14499c5e7e4243fb3ef250eb1244d0f1d/) |
| Stencil-scale A/B | GPU-activation checkout's `outputs/pyro-resolution-matrix/stencil-scale/`. `sparse.py` generates the field-readback variant, `dense.py` provides dense fields, `evidence.py` compares channels and `time_pair.py`/ `summarize_perf.py` measures the native pair. The A/B changes the host's airflow stencil parameter from 1 to `1 / (128 × air_cell_spacing)`, keeping advection spacing and the rest of the input fixed. [Stencil evidence](http://starship:8787/reports/522c4a4e8f10b76af2895dc6da3feb86c1caf5c1461c5d045163e99dd3b7db91/) |

Use the source and evidence maps to select a lane before launching the GPU. A
single stock release executable cannot reproduce all arms. Captured videos
run on a fixed simulation clock, replay timings omit live work, and published
report availability depends on the configured library. The numerical evidence
and recorded experiments remain readable independently.

## Checkpoint validation

The documentation preset was exercised with the new packet in an isolated
Git index. Its standalone rules test used the normal index environment so its
temporary-repository fixture could create its own index. The tracked CPU
sparse topology and wake parity checks also passed. Browser checks loaded the
published report at desktop, tablet, and phone widths in light and dark
themes, including image decode, comparison selection, keyboard filters and the
no-script view. This checkpoint uses retained GPU measurements and launches
no new GPU benchmarks.

The source review rebuilt both native apps and their configuration tests.
At 240 × 135 after 72 headless frames, the candidate's ordinary-domain Fire
and Explosion PNGs matched the `00591003` baseline byte for byte. Vulkan
synchronization validation also covered Fire airflow widths 1 and 1.5 and
Explosion widths 1.375 (coarse flow, optical override, with and without
hot-smoke expansion) and 2.125 (full-resolution flow). The Fire unit-width
study matched the ordinary coarse-flow output in this check. These are
short correctness and compatibility runs.
