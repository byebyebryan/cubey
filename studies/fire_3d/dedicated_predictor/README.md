# Rolling Fire dedicated predictor replay

The fine-material predictor used the generic transport pipeline, which also
contained fine correction and the coarse bridge. This study builds prediction
as its own compute pipeline. It retains the manual mask-aware sampler, the
generic bridge, the dedicated corrector, and the same Jacobi and source settings.
Each tick dispatches the predictor once. Its output feeds the rest of the solve.

On an RTX 5070 Ti, the whole GPU solve fell from 20.13 to 18.99 ms across two
qualified repeats per arm, a 5.7% reduction. Mean prediction fell from 2.61 to
1.34 ms, and whole-solve p95 fell from 26.03 to 24.17 ms. The launch order was
generic, dedicated, dedicated, generic. The GPU comparison scores 440 identical
ticks from each 660-tick replay. Both arms completed the full sequence under
Vulkan synchronization validation, with exact world-key, airflow, and material
digests at ticks 24, 178, 478, 646, and 660.
[Measured replay and trace](http://starship:8787/reports/b83307f04a117de52fd2951faa1ab6714b4abb2e98412452b2a953c1541b63de/)

Replay2 uses a recorded, time-varying brick schedule for both fields, the larger
airflow block layout, and contiguous images reserved for the fitted box. It
isolates the solver on identical active regions. The live GPU-planned prototype
builds activity lists from its own previous fields and source support. It has
separate fixed-air and adaptive configurations and includes shadow and volume
rendering in the windowed path. The published Rolling Fire demo uses the dense
solver. This study qualifies the predictor for the replay. Live adaptive
coverage and frame timing need their own comparison.
[GPU activation and native runs](http://starship:8787/reports/aa55bdd29e774686d4af7ea597f8282b1892515e3361035fa06a68b909ca19ae/)

`predictor.patch` retains the measured host and shader delta. In the measured
bank the dedicated corrector is present in both arms, and the runner verifies
that the candidate adds only the dedicated predictor module. `evidence/`
contains the measured summary, checkpoint digests, and per-tick GPU timings.

## Local reproduction

The retained Vulkan worktree at `15342877` supplies the GPU-planned solver,
release compile database and linked objects. The replay also needs its earlier
`pyro-airflow-filter-ab`, `pyro-corrector-profile`, `gpu-activation-bench`, and
profiling outputs, the reference masks, the original GLSL compiler, and the
NVIDIA driver. Those are local experiment prerequisites. The retained evidence
can be read from a fresh checkout.

From this checkout, pass the path to that experimental worktree. The preparation
script creates `outputs/pyro-dedicated-predictor-rerun` there.

```sh
rtk proxy python3 studies/fire_3d/dedicated_predictor/prepare.py \
  --worktree /path/to/cubey-pyro-gpu-activation
```

From the experimental worktree after preparation, run:

```sh
rtk proxy python3 outputs/pyro-dedicated-predictor-rerun/build_replay.py
rtk proxy python3 outputs/pyro-dedicated-predictor-rerun/run.py smoke validation generic dedicated
rtk proxy python3 outputs/pyro-dedicated-predictor-rerun/run.py matched timing generic dedicated dedicated generic
rtk proxy python3 outputs/pyro-dedicated-predictor-rerun/run.py validated validation generic dedicated --validation-ticks 660
rtk proxy python3 outputs/pyro-dedicated-predictor-rerun/summarize.py
```
