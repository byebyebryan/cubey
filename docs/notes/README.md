# Notes

Current behavior belongs in the [project guides](../README.md#project-docs),
[architecture](../architecture/README.md) and [roadmap](../roadmap.md). Notes
record operating workflows, decisions and point-in-time evidence; an old
“current”, “next” or “plan” is not an active backlog or a present-build promise.
Promote stable contracts into their owning guide when behavior changes.

For Terrain Water, begin with the [current behavior reference](../../projects/terrain_water/current_reference.md)
and [decision/evidence map](../../studies/fluid_25d/notes/development_map.md).
The [study index](../../studies/README.md) owns retained harnesses and their
optional inputs; the [archive](../archive/README.md) owns retired applications
and completed foundation phases.

<a id="entries"></a>

## Operating guides

- [Performance Profiling Notes](performance-profiling.md): repeatable host/GPU profiling workflow; compare matched runs, not GUI FPS.
- [Ocean Visual Captures](ocean-visual-captures.md): canonical capture matrix for the current Ocean renderer.
- [glTF Staged-Loading Profile](gltf-loading-profile.md): pinned corpus and release-profile workflow; recorded timings belong to their measured source.
- [Procedural Shader Parity](procedural-shader-parity.md): CPU/GLSL parity contracts for mechanical helper migrations.

## Decisions and integration checkpoints

These records explain why the current contracts exist. Their measurements,
manual-acceptance limits and historical sections retain their original scope;
the architecture and project guides remain current authority.

- [Native TAA foundation results](taa-foundation-closeout.md) and
  [evidence](../evidence/taa-foundation-2026-11/README.md): opt-in shared
  forward/SDF history and resolve, matched observatory/rigid-motion comparisons,
  reference parity and native lifecycle/cost limits.
- [Native TAA foundation plan](taa-foundation-plan.md): retained implementation
  contract, showcase choice, consumer order and acceptance gates.
- [Temporal rendering beyond forward](temporal-consumers-2026-11.md): native
  SDF motion and cut, cloud phase history and composition, and opaque fixed RT.
- [Native TAA Auto dogfood](taa-auto-dogfood-2026-11.md): shared application
  policy, admission by project, and native launch and motion results.
- [DLSS Super Resolution qualification](dlss-super-resolution-2026-11.md):
  native Vulkan NGX, opaque Viewer integration, and paired quality and costs.
- [Opaque SDF and fixed RT DLSS](dlss-opaque-producers-2026-11.md): shared
  reconstruction inputs, matching controls, and native validation.
- [RT material workshop plan](raytracing-material-workshop-plan.md): proposed
  shared twelve-recipe forward/SDF/RT workshop under matched clear atmosphere,
  with rough specular transport, per-material optics and bounded sampling.
- [Dragon glass research and plan](raytracing-dragon-glass-plan.md) and
  [mesh audit evidence](../evidence/raytracing-dragon-glass-research-2026-11/README.md):
  optical-volume requirements, model preparation and staged glass qualification.
- [Dragon optical preparation results](raytracing-dragon-glass-g0-results.md) and
  [repair evidence](../evidence/raytracing-dragon-optical-preparation-2026-11/README.md):
  local repair trials, measured shape changes and subsequent model acceptance.
- [Certified dragon glass first pass](raytracing-dragon-glass-first-pass.md) and
  [native/transport evidence](../evidence/raytracing-dragon-glass-first-pass-2026-11/README.md):
  full-scene glass under shared atmosphere, independent marble support and
  remaining motion, filtering and illumination limits.
- [Dragon glass review fixes](raytracing-dragon-glass-review-fixes.md) and
  [regression evidence](../evidence/raytracing-dragon-glass-review-fixes-2026-11/README.md):
  complete adjacency-memory accounting and enforced preset transport acceptance.
- [Dragon glass quality research and proposed G3 plan](raytracing-dragon-glass-quality-plan.md) and
  [research evidence](../evidence/raytracing-dragon-glass-quality-research-2026-11/README.md):
  separate convergence, optical-normal and filtering experiments before choosing
  a live sampling or temporal reconstruction budget.
- [Dragon glass Q0 measurement results](raytracing-dragon-glass-q0-results.md) and
  [measurement evidence](../evidence/raytracing-dragon-glass-q0-2026-11/README.md):
  raw convergence, solar variance and native motion costs; the high-SPP full-HD
  medium failure it exposed was subsequently corrected and requalified in Q0.1.
- [Dragon glass Q0.1 numerical replay research and plan](raytracing-dragon-glass-q01-plan.md) and
  [research evidence](../evidence/raytracing-dragon-glass-q01-research-2026-11/README.md):
  distinguish missing exits, wrong-instance hits and facing disagreements;
  select a correction from an exact failing-path journal before requalification.
- [Dragon glass Q0.1 replay results](raytracing-dragon-glass-q01-results.md) and
  [replay evidence](../evidence/raytracing-dragon-glass-q01-2026-11/README.md):
  exact origin-offset/exit crossing, a fixed tracing frame and projected crease
  bounds; the original controls and all six independent full-HD references pass.
- [Dragon glass Q1 optical-normal plan](raytracing-dragon-glass-q1-plan.md) and
  [research record](../evidence/raytracing-dragon-glass-q1-research-2026-11/README.md):
  one guarded smooth-interface experiment with whole-interface fallback,
  analytic/dragon controls and a separate textured-filtering promotion gate.
- [Dragon glass Q1 results](raytracing-dragon-glass-q1-results.md) and
  [control evidence](../evidence/raytracing-dragon-glass-q1-2026-11/README.md):
  GPU-reproduced fallback jumps and nonconservative flux reject the first
  candidate before native/dragon integration; geometric rendering is retained.
- [Dragon glass visual normal comparison](raytracing-dragon-glass-normal-looks.md) and
  [paired capture evidence](../evidence/raytracing-dragon-glass-normal-looks-2026-11/README.md):
  actual geometric/smooth dragon stills in private builds, with full-scene
  toggles, detail crops, independent-seed and sky-only controls for demo review.
- [Dragon glass smooth default](raytracing-dragon-glass-smooth-default.md):
  adopts the reviewed smooth appearance for the demo, with a saved native/CLI
  switch and the analytical limitations retained separately.
- [Dragon glass solar speckles](raytracing-dragon-glass-speckle.md):
  matched sky/sun, independent seeds, sample tails and a private broader-sun
  preview; proposes a bounded appearance trial for the solar contribution.
- [Established glass-noise solutions](raytracing-dragon-glass-noise-solutions.md):
  production contribution clamping, standard denoising, footprints and layered
  reconstruction; TIR path replays refine the recommended first comparison.
- [Dragon glass noise-control results](raytracing-dragon-glass-noise-controls.md):
  opt-in HDR clamp and offline OIDN compared at 128/512 samples with two seeds;
  adopts the reviewed cap 100 for the demo, retaining an explicit raw opt-out.
- [Dragon glass moving-camera research](raytracing-dragon-motion-research.md):
  retained survey of temporal denoisers and glass-aware path guides; its
  NRD-first proposal is superseded by the simpler demo direction.
- [Dragon RT demo transport plan](raytracing-dragon-demo-transport-plan.md):
  proposed deterministic glass, shared cached PBR/sky and fixed per-frame
  sampling, with one bounded prototype before deciding on adoption.
- [Dragon RT demo and forward comparison results](raytracing-dragon-demo-results.md):
  opt-in fixed-quality glass, a shared-renderer forward baseline, matched native
  recordings and the measured two/four-sample cost and capacity limits.
- [Forward dragon correctness audit](raytracing-forward-dragon-audit.md):
  correct the comparison source choice and tangent attributes; validate actual
  material inputs, mesh entry, refraction arithmetic and source routing.
- [Dragon demo closeout](raytracing-dragon-demo-closeout.md): three retained
  rendering modes, matched launch views, current native motion/cost evidence,
  prepared site entry and accepted motion-shimmer boundary.
- [Forward dragon scene transparency](raytracing-forward-transparency.md):
  prove local marble visibility and combine opaque camera data with refracted
  sky in the hybrid comparison preset.
- [Forward glass transmission research](forward-transmission-research-plan.md):
  measured sphere geometry and camera/environment direction mismatch, pinned
  renderer references and a proposed environment-transmission comparison pass.
- [Forward transmission results](forward-transmission-results.md): qualified
  environment lookup, retained current-session screen controls, native/glTF
  checks, matched media and remaining optical/retention limits.
- [Ray tracing reflective dragon](raytracing-reflective-dragon.md): separate primitive
  optical proofs, then a reflective dragon alone on a small base.
- [Ray tracing contained scene](raytracing-contained-scene.md): a compact shaped
  base and revised native composition replace the broad presentation floor.
- [Ray tracing optics results](raytracing-optics-results.md): shared clear sky,
  sharp scene mirrors and closed-glass refraction, with numerical, native and cost evidence.
- [Ray tracing reflections and refraction plan](raytracing-optics-plan.md): implemented
  shared clear-sky lighting, sharp scene reflections and closed-prism refraction,
  bounded optical transport and qualification; diffuse GI/cloud composition deferred.
- [Ray tracing first pass results](raytracing-first-pass-results.md): implemented
  hardware dragon renderer, reference/numerical/window qualification, timing and
  memory scopes, preservation and remaining acceptance boundaries.
- [Ray tracing first pass plan](raytracing-first-pass-plan.md): initial dedicated
  renderer contract, pinned reference and later SDF comparison boundary.
- [SDF thread closeout](sdf-thread-closeout.md): the complete port/content/material
  journey, accepted results and deferred experiments; its publication section is
  explicitly an as-of-2026-10-24 checkpoint.
- [SDF field-update investigation](sdf-field-update-investigation.md): fresh
  construction/history costs, locality constraints, primary research and a
  proposed exact CSG-pruning experiment; retained as the pre-implementation baseline.
- [SDF representation, hybrid tracing and history review](sdf-representation-design-review.md):
  the broader pre-decision evaluation of original projectR intent, sharp-feature
  reconstruction, undo, smoothing/groups and alternative rendering/model choices.
- [SDF tracing/cache comparison plan](sdf-tracing-comparison-plan.md): bounded
  native comparison contracts, controls, fixture/action matrix, implementation
  checkpoints and proposed acceptance targets; no candidate is selected yet.
- [SDF tracing/cache comparison result](sdf-tracing-comparison-results.md): implemented
  opt-in controls, qualified region programs, undo/publication checks, measured
  Robot/Guardian tradeoffs and a recommendation to retain the sampled default.
- [SDF comparison execution receipt](sdf-tracing-comparison-progress.md): local
  checkpoint and candidate revisions, completed gates and explicit limitations.
- [SDF acceleration research plan](sdf-acceleration-research-plan.md) and
  [primary-source evidence](../evidence/sdf-acceleration-research-2026-10/README.md):
  staged root/region bound experiments and deferred alternatives.
- [SDF acceleration loop progress](sdf-acceleration-loop-progress.md): bounded
  E0–E3 implementation, qualification and measurement checkpoints.
- [SDF acceleration loop results](sdf-acceleration-loop-results.md): completed
  empty-space experiments, memory/edit gains, measured frame limits and retained
  native boundary behavior; the sampled default is unchanged.
- [Guardian current-candidate frame profile](sdf-guardian-frame-profile-progress.md):
  stage ablations, driver compiler statistics and qualified shader-specialization
  diagnostics for the measured full-HD rear-view cost.
- [SDF optimization investigation](sdf-optimization-investigation.md) and
  [opportunities](sdf-optimization-opportunities.md): current-path controls,
  a private zero-light shadow probe and bounded query-cost trials.
- [SDF source-query optimization plan](sdf-source-query-optimization-plan.md):
  proposed shadow-culling qualification and independent prepared-cone trial,
  with numerical, publication, performance and rollback gates.
- [SDF source-query optimization progress](sdf-source-query-optimization-progress.md):
  implementation checkpoints and qualification boundaries for that loop.
- [SDF source-query optimization results](sdf-source-query-optimization-results.md):
  qualified automatic shadow culling, explicit prepared/combined studies,
  final matched timings and preserved numerical/publication contracts.
- [SDF query acceleration research plan](sdf-query-acceleration-research-plan.md):
  primary-source comparison of guarded stepping and finer pruning, current
  workload gaps, sparse-level capacity scenarios and proposed experiment gates.
- [SDF query acceleration loop progress](sdf-query-acceleration-progress.md):
  qualified current-path workload, bounded child-pruning pilot and guarded-step
  experiment checkpoints.
- [SDF query acceleration results](sdf-query-acceleration-results.md): adaptive
  headless study gains, frozen numerical checks, retained shadow-pixel differences
  and the CPU construction limit on full near-surface refinement.
- [SDF quality/speed research plan](sdf-quality-speed-research-plan.md): proposed
  matched cached/analytical endpoints, reconstruction versus representation
  diagnosis, quality/motion measurements and bounded approximation candidates.
- [SDF quality/speed results](sdf-quality-speed-results.md): cached refinement and
  source normals, measured preview tradeoffs and remaining geometry limits.
- [SDF render-mode promotion plan](sdf-render-mode-promotion-plan.md): selectable
  modes, real SS1/SS2 defaults, runtime transitions and Balanced qualification.
- [SDF render-mode promotion results](sdf-render-mode-promotion-results.md):
  native mode/sample controls, Balanced default, accelerated Analytical and
  measured frame/edit/setup costs.
- [SDF continuous-editing research and proposed validation plan](sdf-continuous-editing-research-plan.md):
  projectR carryover, primary research, live/cached geometry contracts, bake
  handoff, stroke capacity, deadline/throughput gates and staged native trials.
- [SDF frozen-base live-edit execution](sdf-live-edit-experiment-progress.md):
  private native candidates, source and cache contracts, tail admission and
  pending-edit handoff evidence.
- [SDF frozen-base live-edit results](sdf-live-edit-results.md): native geometry,
  full shaded tail costs, failed sampled handoff and the next bounded decision.
- [Cached plus one pending edit study](sdf-cached-one-edit-study.md): Cached default,
  unchanged zero-edit path, one convex add/cut preview and serialized cache commit.
- [SDF cache-commit research and proposed experiment](sdf-cache-commit-research-plan.md):
  hard-edit sample reuse, exact regional canonical sampling, source/precision
  boundaries and conditional local storage/time-budget experiments.
- [Cached commit loop execution](sdf-cached-commit-loop-progress.md): private
  sample-reuse/canonical-pruning qualification and measured commit checkpoints.
- [Cached commit reuse results](sdf-cached-commit-results.md): identical raw
  Cached fields, matched commit speedups, rejected regional sampling and the
  measured case for local storage and bounded maintenance.
- [Local cache updates and eight pending edits](sdf-local-edit-research-plan.md):
  active-brick distance bounds, local tree changes, stable slots, copied candidates,
  bounded pending prefixes and proposed scheduling/service-rate experiments.
- [Local update loop execution](sdf-local-edit-loop-progress.md): scoped native
  locality, stable-slot, eight-edit and scheduled-publication checkpoints.
- [Local cache and eight-edit results](sdf-local-edit-results.md): exact local
  updates, cheap sphere intervals, four/four handoff, sliced-work cost and the
  Guardian service-rate stop gate.
- [Interactive editing followup plan](sdf-interactive-edit-followup-plan.md):
  Guardian commit-service priorities, varying-radius rounded brush segments,
  spatial path/width admission and worker preparation, with conditional
  exact/approximate alternatives.
- [Interactive editing results](sdf-interactive-edit-results.md): qualified
  tapered preview/local commits, bounded worker service, path/width sampling
  work and the retained Guardian throughput miss.
- [Interactive editing solution research](sdf-interactive-edit-solution-research.md):
  source-preparation audit, offline scheduling bounds, safe publication,
  exact-center validity and the proposed next experiment.
- [Bounded edit-service execution](sdf-edit-service-execution-plan.md):
  validation controls, preparation/submission changes and gated finite strokes.
- [Bounded edit-service results](sdf-edit-service-results.md): preparation and
  dispatch savings, fixed-budget misses and the finite online-input prototype.
- [SDF quality/speed execution](sdf-quality-speed-progress.md): matched endpoint,
  native quality-diagnostic, candidate and final-decision checkpoints.
- [SDF source shader selection scope](sdf-shader-selection-loop.md) and
  [results](sdf-shader-selection-results.md): qualified prebuilt lit/debug and
  published-material selection, exact capture parity, current 1080p measurements
  and remaining startup/frame-time limits.
- [Guardian frame-profile findings](sdf-guardian-frame-profile-results.md):
  a byte-identical specialization reduces approximately 51 ms to 21 ms;
  compiled shader cost is a major issue; the following shader-selection loop implements the bounded source route.
- [cubey-site handoff](cubey-site-handoff.md): the user's full presentation-site
  direction and source/media inventory at intake; the implementation and release
  outcome is recorded in the progress record and current [site guide](../../site/README.md).
- [Documentation/media reconciliation](cubey-docs-media-reconciliation.md):
  approved reconciliation of current guide ownership, note status and media
  provenance after the published-site cutover.
- [Current-doc source reconciliation](cubey-docs-source-reconciliation.md):
  current startup/ownership guidance, complete native showcase links and the
  versioned loading-profile reader repair with historical replay preservation.
- [Cubey native showcase refinement](cubey-site-native-showcases.md): landscape
  recaptures, matched twelve-material films, cut examples and publication evidence.
- [Cubey hover-preview trial](cubey-site-hover-preview-trial.md): bounded preview
  assets, native-player handoff, loading policies and GitHub Pages media limits.
- [Cubey default hover previews](cubey-site-default-hover-previews.md): all
  film-backed selections, importer preparation, parent attribution and build checks.
- [Cubey showcase polish](cubey-site-polish.md): full-site copy and layout review,
  clearer source credits, narrow-screen refinements and browser acceptance scope.
- [Cubey SDF presentation story](cubey-site-sdf-story.md): the published web
  chapter, its native construction/cut sources, interactive 2D explanations,
  development history, publication receipt and limits.

- [SDF implementation evidence](sdf-implementation-evidence.md): native field, traversal and batch checkpoints for the boxes-only port.
- [SDF procedural prototype closeout](sdf-procedural-prototype-closeout.md):
  settled historical carving presentation, final camera/source checkpoint and
  its boundary as a procedural tech demo.
- [SDF authored content evidence](sdf-authored-content-evidence.md): the first survey robot, grouped geometry/material contracts and native visual/performance qualification.
- [SDF authored history evidence](sdf-authored-history-evidence.md): edit-by-edit robot construction, cut previews, step controls and native state/replay qualification.
- [SDF robot detail evidence](sdf-robot-detail-evidence.md): the mechanical detail variant, matched visual comparisons and atlas-sampling precision correction.
- [SDF robot field-kit evidence](sdf-robot-fieldkit-evidence.md): further authored assemblies, torus/cone/smooth-subtraction contracts and next vocabulary decisions.
- [SDF robot joint review](sdf-robot-joint-review.md): pose-derived hinge frames, continuous leg centerlines and independent modeling-intent checks after user review.
- [SDF sculpture study evidence](sdf-sculpture-study-evidence.md): four authored sculptures, native construction histories, measured costs and the published comparison gallery; user visual acceptance remains separate.
- [SDF guardian and driftwood refinement evidence](sdf-guardian-driftwood-refinement-evidence.md): follow-up modeling and native qualification; user review removes guardian chips and retires driftwood from the active presentation.
- [SDF organic guardian evidence](sdf-guardian-organic-evidence.md): a separate
  1,011-leaf sculpt, organic form changes, normal-aware authoring and bounded
  capacity/history scaling after user review.
- [SDF mirrored stroke evidence](sdf-mirror-evidence.md): atomic bilateral
  authoring, the 65-operation guardian, paired previews/undo, native qualification
  and measured rendering/build costs.
- [SDF procedural material evidence](sdf-procedural-materials-evidence.md):
  continuous limestone/marble surfaces, filtered bump, material cache controls,
  the uniform-material shading shortcut and matching native presentation.
- [SDF material contrast pass](sdf-material-contrast-pass.md): neutral reference,
  ivory ceramic and granular rough-diffuse terracotta, with component diagnostics
  and paired before/after review.
- [SDF material-set evidence](sdf-material-study-evidence.md): shared sphere/
  guardian catalog, opt-in generated IBL, matte clay, ceramic and bronze,
  with qualified sphere glass and the guardian's explicit transport limit.
- [SDF environment presentation evidence](sdf-environment-presentation-evidence.md):
  measured glass budgets, shared atmosphere/cloud integration and the qualified
  horizon/sampling follow-up on the accepted material set.
- [SDF guardian closeout](sdf-guardian-closeout.md): settled organic mirrored
  sculpture, limestone and subtle stylized marble, with the whole-piece review,
  evidence map, accepted limits and separate presentation follow-up boundary.
- [SDF rounded stroke contract](sdf-rounded-stroke-contract.md): tapered endpoint spheres, conservative bounds and independent/native qualification for sculptural strokes.

- [glTF Viewer V1 Closure](gltf-viewer-v1-closure.md): closed single-asset milestone, accepted limits and reopen gates.
- [Dynamic Environment Probe Coherence](dynamic-environment-probe-coherence.md): coherent full-cubemap publication and consumer handoff.
- [Surface Ocean V1](ocean-surface-v1.md): accepted local-water product boundary.
- [Ocean Cloud Lighting V1](ocean-cloud-lighting-v1.md): explicit cloud lighting/reflection products and surface-only limits.
- [Ocean Surface Foundation Promotion](ocean-surface-foundation-promotion.md): shared runtime promotion; performance claims retain their recorded qualification scope.
- [Cloud Foundation Integration Checkpoint](cloud-foundation-integration-checkpoint.md): shared surface-cloud ownership; old Planet/reference integrations remain historical.
- [Sky and Celestial Current State](sky-celestial-current-state.md): shared celestial checkpoint; Planet-specific sections describe the retired integration.
- [Procedural Star Field V2](star-field-v2.md): analytic star field and diagnostic contract.
- [Terrain Project Map](terrain-project-map.md): current product versus frozen/paused lanes.
- [Terrain Product Promotion](terrain-product-promotion.md): far-backdrop promotion and ownership boundary.
- [Terrain And Foundation Closure](terrain-foundation-closure-2026-07-22.md): source/product caches and generated-atlas adoption.
- [Terrain Backdrop Foundation Promotion](terrain-backdrop-foundation-promotion.md): second-consumer promotion and acceptance gates.
- [Terrain Source Preset Contract](terrain-source-preset-contract.md): explicit source recipes, availability states and cache boundary.
- [Terrain Raster Backdrop V1](terrain-raster-backdrop-v1.md): external-raster product and natural placement checkpoint.
- [Terrain Rendering Envelope V1](terrain-rendering-envelope-v1.md): far-backdrop geometry/detail limits.
- [Terrain Visual Fidelity Strategy](terrain-visual-fidelity-strategy.md): bounded evidence required before reopening the accepted backdrop.

- [Material workshops evidence](material-workshops-evidence.md): implemented mesh/SDF front doors, shared content, native qualification, measured costs and review report.
- [Material library expansion evidence](material-library-evidence.md): versioned
  twelve-material library, native mesh/SDF comparisons, bounded edit/resource
  checks, retained control images and the published review report.
- [Material presentation evidence](material-presentation-evidence.md): the
  implemented PBR/SDF stories, saved cut states, source identities and scoped
  qualification; human visual acceptance remains a separate gate.
- [SDF material workshop contract](sdf-material-workshop-plan.md): shared recipes and compact CSG inspection on the existing renderer.

## Exploration candidates

These records retain research, implementation plans and deferred experiments.
Each record's status and evidence link identifies what is implemented.

- [Smoke 2D visual explanation](smoke-2d-explanation-plan.md): a local preview
  with three grid-based advection views, pressure projection, single-plume
  recordings, and the Navier–Stokes equations.
- [Cubey presentation-site implementation brief](cubey-site-plan.md): subject-led
  showcase and component/page contracts. Its pre-release acceptance boundaries
  are planning-time snapshots; the implementation and release are recorded in
  the progress note, with current details in the [site guide](../../site/README.md).
- [Cubey site structure specification](cubey-site-structure.md): eight subjects,
  demo/variant models, feature-led glTF, representative mockups and visitor paths;
  the proposed eight-subject roster is design history.
- [Cubey structure/design refinement](cubey-site-refinement.md): follow-on review,
  visual directory, visible chapters, fewer repeated pages and purposeful native
  comparisons from before implementation.
- [Cubey site implementation progress](cubey-site-implementation-progress.md):
  authored Astro site, initial public release and README cutover; later hover and
  SDF chapter publications have their own linked receipts.
- [Cubey workshop-alignment review](cubey-site-workshop-alignment.md): personal
  workshop identity, coding-agent collaboration, experiment/foundation feedback,
  connected demo mockups and the completed pre-implementation design review.
- [Cubey site content map](cubey-site-content-map.json): source-guided presentation
  inventory across fourteen native projects, with proposed scenes and media gaps.
- [Cubey showcase design review](cubey-site-design-review.md): historical dark/
  light studies; A selected, with the earlier six-demo roster now superseded.
- [Cubey site design-loop progress](cubey-site-design-progress.md): completed
  design-only structure, refinement and workshop-alignment goals, with milestones
  and evidence; production implementation followed as a separate phase.
- [Material library expansion plan](material-library-expansion-plan.md): the
  implemented five-surface expansion, shared catalog/persistence contracts,
  bounded rendering additions and native acceptance; current contracts belong
  in [shared material architecture](../architecture/material-recipes.md).
- [Material and SDF demo roadmap](material-demo-roadmap.md): staged mesh PBR
  material workshop, SDF material workshop and authored-content showcase, with
  shared material recipes/evaluation and separate completion boundaries. Stage C
  remains the separate native authored-content showcase; the published web
  chapter is an editorial layer, not its completion.
- [Material workshop presentation plan](material-presentation-plan.md): the
  completed two-story proposal for stages A/B; native shot-choice acceptance and
  the separate Stage C showcase remain distinct.
- [PBR material demo plan](pbr-material-demo-plan.md): proposed seven-material
  mesh workshop, portable procedural content, bounded live editing, retained
  environment integration and native presentation/acceptance checkpoints; the
  implemented behavior is in the [PBR guide](../../projects/pbr_materials/README.md).
- [projectR architecture and source review](projectr-architecture-review.md):
  edit representation, hierarchy and brick construction, renderer generations,
  interaction, persistence and source-level correctness findings.
- [projectR development history](projectr-development-history.md): the original
  commit-message journey through meshing, brick filtering, hybrid tracing,
  incremental updates and the renderer fork.
- [SDF / projectR port exploration](sdf-projectr-port-exploration.md): a bounded
  procedural rendering demo first, with learned-content and authoring
  experiments retained for later selection.
- [SDF project implementation plan](sdf-projectr-port-plan.md): proposed renderer
  boundary, complete recipe model, native milestones, resource limits and
  visual/performance acceptance for the first procedural demo.
- [SDF authored content plan](sdf-authored-content-plan.md): a first stylized
  robot, early native blockout review, grouped composition and plain materials;
  implemented and positively reviewed, with later detail and joint revisions
  complete; current behavior is in the [SDF guide](../../projects/sdf/README.md).
- [Three authored SDF content directions](sdf-content-audition-2026-11.md): native
  shell, pavilion and manifold blockouts, intact/section views, source recipes
  and the first sparse audition; the user requested a more detailed architectural direction.
- [Architectural SDF diorama drafts](sdf-diorama-drafts-2026-11.md): canal mill,
  hill observatory and terraced courtyard with complete settings, more detailed
  native models and two captured views each; the observatory was selected.
- [Selected observatory detail passes](sdf-observatory-detail-2026-11.md): richer
  site/facade, dome mechanism, telescope and furnished interior, with a scoped
  native architectural section and original-draft comparison.
- [Observatory layout and dome cleanup](sdf-observatory-cleanup-2026-11.md):
  supported stairs and landings, a separate observing pad, coherent slit trim,
  and enlarged round/square base candidates after user visual review.
- [Sculptural SDF clay drafts](sdf-sculptural-drafts-2026-11.md): a coiled sleeper,
  forest spirit and eroded refuge, each with carved/uncarved states and another
  angle; rejected for undefined form after reconsidering the mechanical dioramas.
- [Sculptural SDF reference research](sdf-sculptural-references-2026-11.md): tiger
  netsuke, Pompon owl, Zhelong Xu guardian and Quilez Snail; visual sources and a
  proposed faithful tiger study before further authored content.
- [SDF sculpture study plan](sdf-sculpture-study-plan.md): the four-subject
  goal loop for a guardian bust, pierced vessel, carved arch and driftwood,
  with shared authoring gaps, construction presentation and native review gates;
  implemented and delivered for visual review.
- [SDF guardian and driftwood refinement plan](sdf-guardian-driftwood-refinement-plan.md):
  implemented follow-up to user review, developing the guardian's sculpted detail
  and revising driftwood's forms, broken ends and grain before fine detail;
  qualified and delivered as a matched native comparison gallery, followed by
  guardian cleanup and retirement of the unsuccessful driftwood candidate.
- [SDF organic guardian plan](sdf-guardian-organic-plan.md): a separate organic
  sculpt, roughly 1,000 leaf reveals, bounded capacity and history-loading work,
  with native form and presentation checkpoints; the later user verdict is in
  [Guardian closeout](sdf-guardian-closeout.md).
- [SDF mirrored stroke plan](sdf-mirror-plan.md): implemented X mirror authoring
  and grouped history, preserving explicit geometry and legacy leaf histories.
- [SDF procedural material plan](sdf-procedural-materials-plan.md): implemented
  limestone and honed-marble audition on the unchanged mirrored guardian,
  with native surface/history qualification and separate pattern/bump costs.
- [SDF marble mineral plan](sdf-marble-minerals-plan.md): correlate warm vein
  cores, cream shoulders and pockets through the existing warped structure;
  implemented with native visual, filtering, compatibility and performance
  checkpoints.
- [SDF marble region plan](sdf-marble-regions-plan.md): implemented native
  swatch study for cream regions with their own boundaries and internal
  streaks, partially correlated with veins; settled at subtle strength.
- [SDF material set and showcase plan](sdf-material-study-plan.md): implemented
  sphere-first material foundation and unchanged guardian comparison, with
  dry clay, ceramic, bronze, bounded glass and retained effort/acceptance gates.
- [SDF environment presentation plan](sdf-environment-presentation-plan.md):
  implemented 4/8/16 glass comparison, opt-in shared atmosphere/cloud reflections,
  and a bounded low-sun presentation on the accepted material set, followed by
  restoration of shared cloud horizon handling and a visible-backdrop correction.

## Historical research and study records

Completed, rejected, superseded and optional experiments are grouped below.
Read each record's verdict and source/input boundary before reproducing it.
In particular, the cloud pre-merge and terrain process plans describe removed
implementations; they do not reopen frozen reference studies. Current cloud
work uses Atmosphere; current terrain work uses the promoted Terrain product
or a separately chosen new product.

### Sky and cloud research and superseded capture plans

- [Atmosphere Rendering Research](atmosphere-rendering-research.md)
- [Celestial Rendering Research](celestial-rendering-research.md)
- [Cloud Pre-Merge Checkpoint](cloud-pre-merge-checkpoint.md)
- [Cloud And Weather Rendering Research](cloud-weather-rendering-research.md)
- [Procedural Milky Way V2 Research](milky-way-v2-research.md)
- [Geometry Moon Migration](sky-geometry-moon-migration.md)
- [Geometry Moon Migration Captures](sky-moon-geo-migration-captures.md)
- [Moon Surface Detail Captures](sky-moon-surface-detail-captures.md)
- [Moon Surface Detail Plan](sky-moon-surface-detail-plan.md)
- [Sky Validation Baseline](sky-validation-baseline.md)
- [Sky Visual Baseline Review](sky-visual-baseline-review.md)
- [Sky Visual Iteration Plan](sky-visual-iteration-plan.md)
- [Sky Visual Pass 001 Post-Sun Review](sky-visual-pass-001-post-sun-review.md)
- [Sky Visual Pass 001 Review](sky-visual-pass-001-review.md)

### Ocean and liquid performance or presentation studies

- [Ocean Cloud Reflection Strategy](ocean-cloud-reflection-strategy.md)
- [Ocean Performance Notes](ocean-performance.md)
- [Scene Ocean Performance Study](ocean-scene-performance-study.md)
- [Water 3D Profiling Notes](water-3d-profiling.md)

### Builtin Fluid and terrain-water study lineage

- [Fluid 2.5D dynamics study V1](fluid-25d-dynamics-study-v1.md)
- [Fluid 2.5D sustained-headwaters bankfull study V1](fluid-25d-headwaters-bankfull-v1.md)
- [Fluid 2.5D headwaters resolution and speed study V1](fluid-25d-headwaters-resolution-speed-v1.md)
- [Fluid 2.5D headwaters supply and speed study V1](fluid-25d-headwaters-supply-speed-v1.md)
- [Hillside conservation and transport V3](fluid-25d-hillside-conservation-transport-v3.md)
- [Macro hillside-flow study V1](fluid-25d-hillside-flow-study-v1.md)
- [Hillside motion and readability V4](fluid-25d-hillside-motion-readability-v4.md)
- [Hillside Rain V2: camera bounds and downhill transport diagnosis](fluid-25d-hillside-rain-v2-transport-diagnosis.md)
- [Hillside Rain V3: bounded CPU transport correction study](fluid-25d-hillside-rain-v3-cpu-transport-study.md)
- [Hillside Rain V4: shared-geometry CPU study](fluid-25d-hillside-rain-v4-geometry-study.md)
- [Sustained hillside flow V2](fluid-25d-hillside-sustained-flow-v2.md)
- [Native Terrain Diffusion flow-site survey V1 — 2026-09-25](fluid-25d-native-flow-site-survey-v1.md)
- [Native Terrain Diffusion sustained-flow preflight V1 — 2026-09-25](fluid-25d-native-sustained-flow-preflight-v1.md)
- [Fluid 2.5D natural-reach study V1 — 2026-09-23](fluid-25d-natural-reach-study-v1.md)
- [Fluid 2.5D rain catchment study V1 (2026-09-24)](fluid-25d-rain-catchment-study-v1.md)
- [Fluid 2.5D rain-pool terrain screen V1 (2026-09-24)](fluid-25d-rain-pool-terrain-screen-v1.md)
- [Fluid 2.5D River V0 checkpoint](fluid-25d-river-v0-checkpoint.md)
- [Fluid 2.5D sustained-headwaters control V1](fluid-25d-sustained-headwaters-v1.md)
- [Fluid 2.5D Terrain Diffusion hydrology read V1 — 2026-09-24](fluid-25d-terrain-hydro-read-v1.md)
- [Fluid 2.5D terrain-site water study V1 — 2026-09-23](fluid-25d-terrain-site-water-v1.md)
- [Fluid 2.5D Terrain-Water Audition V1 — 2026-09-15](fluid-25d-terrain-water-audition-v1.md)
- [Fluid 2.5D Terrain-Water Audition V2 — 2026-09-15](fluid-25d-terrain-water-audition-v2.md)
- [Fluid 2.5D Transport Readability V1](fluid-25d-transport-readability-v1.md)
- [Fluid 2.5D quiet water-edge spike](fluid25d-bank-edge-v1.md)
- [Fluid 2.5D opt-in cascade cues V1](fluid25d-cascade-cues-v1.md)
- [Fluid 2.5D climate-informed procedural surface V1](fluid25d-climate-surface-v1.md)
- [Fluid 2.5D bare macro-terrain and rainfall V4](fluid25d-macro-terrain-v4.md)
- [Optional shallow-water treatments](fluid25d-shallow-water-options-v1.md)
- [Fluid 2.5D opt-in steep-flow presentation spike](fluid25d-steep-flow-v1.md)
- [Fluid 2.5D terrain material study V3](fluid25d-terrain-material-v3.md)
- [Fluid 2.5D water-film presentation V5](fluid25d-water-film-v5.md)

### Terrain research, completed experiments and superseded plans

- [Backdrop Surface Placement](backdrop-surface-placement.md)
- [Terrain Anisotropic Mountain Profile Plan](terrain-anisotropic-mountain-profile-plan.md)
- [Terrain Backdrop Foreground Clearance](terrain-backdrop-foreground-clearance.md)
- [Terrain Backdrop Presentation Study](terrain-backdrop-presentation.md)
- [Terrain Cached Backdrop Pivot](terrain-cached-backdrop-pivot.md)
- [Terrain Cached Backdrop V1 Review](terrain-cached-backdrop-v1-review.md)
- [Terrain Cached Radial Integration](terrain-cached-radial-integration.md)
- [Terrain captured water alignment result](terrain-captured-water-alignment-v1.md)
- [Captured-water landscape context V1](terrain-captured-water-context-v1-plan.md)
- [Terrain captured water integration plan](terrain-captured-water-v1-plan.md)
- [Terrain captured water paired surface plan](terrain-captured-water-v2-plan.md)
- [Terrain Climate Calibration V1](terrain-climate-calibration-v1.md)
- [Terrain Climate Surface Model Research](terrain-climate-surface-model-research.md)
- [Terrain Coherent Height Rule](terrain-coherent-height-rule.md)
- [Rejected Terrain Daylight-Form Study](terrain-daylight-form-v1.md)
- [Terrain Diffusion Desert And Canyon Study](terrain-diffusion-desert-canyon-study.md)
- [Terrain Directional Backdrop Study](terrain-directional-backdrop-study.md)
- [TerrainEngine Reference Port Plan](terrain-engine-reference-port-plan.md)
- [Terrain Erosion Filter Generalization](terrain-erosion-filter-generalization.md)
- [Terrain External Generator Bakeoff Review](terrain-external-generator-bakeoff-review.md)
- [Terrain External Generator Bakeoff](terrain-external-generator-bakeoff.md)
- [Terrain Far-Field V1](terrain-far-field-v1.md)
- [Terrain Graph-First River Plan](terrain-graph-first-river-plan.md)
- [Terrain Landscape Evolution V1 Review](terrain-landscape-evolution-v1-review.md)
- [Terrain Landscape Evolution V1](terrain-landscape-evolution-v1.md)
- [Terrain Landscape Variations V1](terrain-landscape-variations-v1.md)
- [Terrain Lighting And Material V1](terrain-lighting-material-v1.md)
- [Terrain Material V2](terrain-material-v2.md)
- [Terrain Midground Correction V4](terrain-midground-correction-v4.md)
- [Terrain Midground Detail V3](terrain-midground-detail-v3.md)
- [Terrain Mountain Driver Plan](terrain-mountain-driver-plan.md)
- [Terrain Mountain Gully Diagnostic Plan](terrain-mountain-gully-diagnostic-plan.md)
- [Terrain Mountain Hierarchy Plan](terrain-mountain-hierarchy-plan.md)
- [Terrain Mountain Macro Shape Plan](terrain-mountain-macro-shape-plan.md)
- [Terrain Mountain Peak Readability Plan](terrain-mountain-peak-readability-plan.md)
- [Terrain Mountain Profile Correction Plan](terrain-mountain-profile-correction-plan.md)
- [Terrain Mountain Source Process Loop Plan](terrain-mountain-source-process-loop-plan.md)
- [Terrain Mountain Thermal Talus Plan](terrain-mountain-thermal-talus-plan.md)
- [Terrain Mountain Visual Source Pivot](terrain-mountain-visual-source-pivot-plan.md)
- [Mountains-Guided Terrain Source Correction](terrain-mountains-guided-source-correction.md)
- [Terrain Natural Raster Staging](terrain-natural-raster-staging.md)
- [Terrain Orbit Stage Plan](terrain-orbit-stage-plan.md)
- [Terrain Peak-First Mountain Skeleton Plan](terrain-peak-first-mountain-skeleton-plan.md)
- [Terrain Placement Controls](terrain-placement-controls.md)
- [Terrain Process Roadmap](terrain-process-roadmap.md)
- [Terrain Quality Tile Field](terrain-quality-tile-field.md)
- [Terrain Radial Backdrop Macro Baseline](terrain-radial-backdrop-macro-baseline.md)
- [Terrain Radial Backdrop Product V1](terrain-radial-backdrop-product-v1.md)
- [Terrain Radial Fidelity Ablation](terrain-radial-fidelity-ablation.md)
- [Terrain Reboot Current Captures](terrain-reboot-current-captures.md)
- [Terrain Ref Closure](terrain-ref-closure.md)
- [Terrain Ref Presentation Port Plan](terrain-ref-presentation-port-plan.md)
- [Terrain Ref ShaderToy Heightfield Plan](terrain-ref-shadertoy-heightfield-plan.md)
- [Terrain Ref Split Plan](terrain-ref-split-plan.md)
- [Terrain Renderer Preview Plan](terrain-renderer-preview-plan.md)
- [Terrain Rendering Acceptance V1](terrain-rendering-acceptance-v1.md)
- [Terrain Rendering Quality Reset](terrain-rendering-quality-reset.md)
- [Terrain Rendering Refinement](terrain-rendering-refinement.md)
- [Terrain Resolution And Bandwidth Checkpoint](terrain-resolution-bandwidth-checkpoint.md)
- [Terrain Resolution And Bandwidth Prototype](terrain-resolution-bandwidth-prototype.md)
- [Terrain Resolution Scene-Readiness Plan](terrain-resolution-scene-readiness-plan.md)
- [Terrain River Degrid And Stress Pruning Plan](terrain-river-degrid-stress-pruning-plan.md)
- [Terrain River Graph Routing Attempt](terrain-river-graph-routing-attempt.md)
- [Terrain River Stream-Order Corridor Plan](terrain-river-stream-order-corridor-plan.md)
- [Terrain River Terrain Coupling Plan](terrain-river-terrain-coupling-plan.md)
- [Terrain Routing Repair Plan](terrain-routing-repair-plan.md)
- [Terrain ShaderToy Biome Reference Map](terrain-shadertoy-biome-reference-map.md)
- [Terrain ShaderToy Erosion Filter Reference](terrain-shadertoy-erosion-filter-plan.md)
- [ShaderToy Mountains Fidelity Study](terrain-shadertoy-mountains-fidelity.md)
- [Terrain ShaderToy Operator Extraction](terrain-shadertoy-operator-extraction.md)
- [ShaderToy Terrain Source-Shape Studies](terrain-shadertoy-source-shape-studies.md)
- [Terrain Source Bakeoff V1](terrain-source-bakeoff-v1.md)
- [Terrain Source Model Study](terrain-source-model-study.md)
- [Terrain Source v2.1 Refinement Plan](terrain-source-v2-1-refinement-plan.md)
- [Terrain Source V3 Far-Field Hierarchy](terrain-source-v3-hierarchy-plan.md)
- [Terrain Stress Basin Network Reach Plan](terrain-stress-basin-network-reach-plan.md)
- [Terrain Stress Branch Distinctness Plan](terrain-stress-branch-distinctness-plan.md)
- [Terrain Stress Promotion Organic Cleanup Plan](terrain-stress-promotion-organic-cleanup-plan.md)
- [Terrain Stress Trunk Hierarchy Plan](terrain-stress-trunk-hierarchy-plan.md)
- [Terrain Surface Semantics Study](terrain-surface-semantics-study.md)
- [Terrain V1 Baseline Review](terrain-v1-baseline.md)
- [Terrain V1 Reboot Decision](terrain-v1-reboot.md)
- [Terrain V1 Runtime Checkpoint](terrain-v1-runtime-checkpoint.md)
- [Terrain V1 Visual Closure](terrain-visual-closure-v1.md)
- [Terrain Water Bodies Scope](terrain-water-bodies-scope.md)

### SDF procedural prototype and carving lineage

These dated records retain the procedural tests that led to the accepted
carving presentation. Earlier geometry/camera trials remain valid evidence for
their pinned inputs; the [prototype closeout](sdf-procedural-prototype-closeout.md)
owns the final historical presentation and limits.

- [Negative sticks carving plan](sdf-negative-sticks-plan.md)
- [Negative-sticks implementation evidence](sdf-negative-sticks-evidence.md)
- [Subtracting the original slender sticks](sdf-thin-negative-sticks-evidence.md)
- [Negative sticks: intermediate width](sdf-intermediate-width-evidence.md)
- [Negative sphere shape comparison](sdf-negative-sphere-evidence.md)
- [Negative sphere density study](sdf-negative-sphere-density-evidence.md)
- [Dense negative sticks and through-hole introduction](sdf-dense-bore-evidence.md)

### Shared material-library pre-expansion research

- [Material library surface research](material-library-surface-research.md):
  source-pinned capability audit at `7b7bfd07` that informed the completed
  [library expansion](material-library-evidence.md); its “available now” table
  is a historical snapshot, not current capability guidance.

### Procedural research and working history

- [Procedural Consumer Inventory](procedural-consumer-inventory.md)
- [Procedural Terrain Reference Review](procedural-terrain-reference-review.md)
- [Working Notes](working-notes.md)
