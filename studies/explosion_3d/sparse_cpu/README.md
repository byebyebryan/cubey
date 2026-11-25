# Explosion 3D sparse CPU replay

This study retains two CPU experiments from the world-addressed Explosion 3D
replay. Sorted topology uses sequential merges for admission and reciprocal air
faces. Fine faces are generated for capture diagnostics. Wake spans merge
overlapping z ranges with the same x, y and radius, then write the existing
chunk masks. The replay uses the existing Vulkan solver, brick sizes and slot
order.

On the RTX 5070 Ti, median step 68 topology preparation fell from 56.74 to
1.69 ms in the topology-only comparison. Merged spans reduced step 68
activation from 48.45 to 36.84 ms in the evolving replay. With both changes,
late CPU planning plus commit fell from 122.69 to 50.94 ms. Solver p95 fell from
165.06 to 103.60 ms across the 68 steps, before rendering.

`evidence/timing.json` contains three interleaved runs per configuration.
`evidence/audit.json` records matching per-step simulation metadata and SHA-256
of the saved key and field files at steps 5, 30 and 68. The separated-plume
and forced-capacity retry cases also used Vulkan synchronization validation.
`evidence/stream/` contains the streaming span comparison. The grouped
implementation is the study baseline. The independent `benchmark-*.json`
files reconstruct archived CPU inputs and use a different compiler and scope.

## CPU parity checks

From the repository root, run:

```sh
rtk proxy python3 studies/explosion_3d/sparse_cpu/check.py
```

The checks compile the two candidates against the frozen control headers in
`reference/` and exercise all three slot orders, arbitrary key order,
generations, signed bounds, capacity, and wake error precedence.

## Local Vulkan replay

The full replay uses the prior private Vulkan harness, shaders and case inputs
under `outputs/site/explosion-sparse-first-pass/` and
`outputs/site/explosion-world-material/`. Those are local prerequisites for
this replay. The CPU checks and the retained evidence can be used from a fresh
checkout.

```sh
rtk proxy python3 studies/explosion_3d/sparse_cpu/wake/generate_header.py --strategy map
rtk proxy python3 studies/explosion_3d/sparse_cpu/build.py
rtk proxy python3 studies/explosion_3d/sparse_cpu/replay.py audit --run-set repeat
rtk proxy python3 studies/explosion_3d/sparse_cpu/replay.py time --batches 3 --run-set repeat
```

The timing scope includes CPU planning, synchronous Vulkan advance and
post-fence commit. Snapshot export and rendering sit outside this scope.
