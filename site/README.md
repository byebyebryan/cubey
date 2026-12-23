# Cubey presentation site

The component-authored showcase lives here. It presents Cubey as a personal
graphics and simulation workshop and its supporting engine. Demos open on
recorded scenes. Lessons teach fluid simulation and solid modeling through
small interactive examples and recordings. The public site is hosted at
[dev.byebyebryan.com/cubey/](https://dev.byebyebryan.com/cubey/).

Ray tracing is a first-class subject: the dragon leads the home hero and the
Demos overview, with its three rendering paths on `/demos/raytracing/`.
The materials workshop remains a separate subject.

## Build and review

Use Node 22.23.4 or a newer supported even-numbered release, plus npm:

```sh
cd site
npm ci
npm run verify
npm run dev
```

`npm run verify` checks Astro types, content/native-owner coverage, media hashes,
attribution and the built routes/anchors, then builds `dist/`. Build inputs are
tracked source and selected web media. No native executable, GPU, Vulkan/CUDA,
private report host or capture output is needed. `npm run build` builds the static
site alone; `npm run preview` serves its output for review.

Astro 7's preview can run in the background. Stop the owned preview with
`npm exec astro preview stop`. For a custom LAN hostname, pass the specific name
with `npm run preview -- --allowed-hosts your-hostname`.

The implementation uses authored Astro components and plain CSS/JavaScript.
Films play directly in home, subject-directory, simulation and SDF overview
cards as well as scene pages. Navigation links stay outside native player
controls; starting a native film pauses the others. The approved CSG quartet uses
current-source 16:9 native captures. Native images and videos fit without cropping the
subjects or changing their proportions.

Every selected film has a small hover preview in browsing cards; still-only
selections remain still. The current 25 film-backed selections each have a
validated preview. A 350 ms dwell on a fine hover pointer requests a separate,
silent 640x360 / 18 fps excerpt of up to 3.5 seconds. Each clip is H.264/yuv420p,
fast-start and at most 400 KB. The encoder raises CRF through 36 when needed and
fails if a clip still exceeds the budget. Clicking replaces the tile with the
full native player inline. Scene players and the home hero use native controls
from the start, without a separate play overlay. Touch, reduced-motion and
supported data-saving preferences retain native players. With JavaScript
disabled, the same native players remain available.

Preview URLs are assigned only after hover intent. Leaving the card, scrolling
it away, hiding the tab, Escape/Tab, or starting full playback stops previews.
An explicitly playing film blocks hover playback. The encoded preview remains
cached for reuse. `npm run check` verifies that every film-backed selection has
a valid, current preview and receipt; missing or stale parent identities fail
the check. The Node-only site build does not need FFmpeg. The hover policy tests
run with the check command, and browser review checks real playback.

About embeds two original OpenGL recordings in standard YouTube players, with
lazy loading, no autoplay and direct watch links. The 2018 labels are upload
dates. Their source records live in `media/sources/legacy-youtube.json`; these
externally hosted players are separate from the native playback/preview policy.

Credits groups the model and terrain sources first, with the complete capture
table in a native disclosure. Existing capture fragments remain usable. The
[polish review](../docs/notes/cubey-site-polish.md) records the latest copy,
navigation and responsive-layout acceptance scope.

The [SDF story record](../docs/notes/cubey-site-sdf-story.md) owns the first
detailed chapter's evidence and acceptance limits. Its two 2D SVG illustrations
are built into the static HTML, then enhanced with manual, keyboard-accessible
controls. The shared analytic model in `public/scripts/sdf-story.js` is used by
the build, browser and model tests. It is an explanatory illustration, not a
WebGL/native renderer or a live brush editor. The chapter reuses the native
robot film, matched observatory cutaway and material-cut comparison, plus a
labelled historical procedural still. The SDF collection contains the observatory,
robot, canal mill and courtyard; the section is a view within the observatory.

Prepare all selected films automatically using a fresh staging directory. The
script discovers film-backed selections from the manifest, reuses current
previews without reencoding, and keeps successful staging files if a later
encode fails:

```sh
python3 site/tools/prepare-hover-previews.py \
  --output outputs/cubey-site/default-previews-2026-10-25 --import-media
```

Use repeatable `--entry demo-id` options for a subset; unrelated receipt entries
and selections remain intact. A second pass on the same inputs leaves the media
ledger and receipt unchanged. Optional start/duration/CRF overrides live in
[the trim settings](media/receipts/hover-preview-trims.json); unlisted entries
use the shared defaults. Exact trims, encodes, parent identities and hashes are
recorded in [the preview receipt](media/receipts/hover-previews.json).

The materials page shows all twelve spheres together, with Forward PBR / SDF
and dusk / dawn controls. Renderer changes preserve the lighting phase and
playhead; changing phase starts its film from the beginning. Individual frozen
stills remain available in a disclosure. A second native film shows matching
cuts through wood, marble, rusted steel and clear glass. The native presets and
qualification boundaries are documented
[here](../projects/pbr_materials/presets/presentation/README.md); capture identities
and web encoding commands are in [the receipt](media/receipts/native-showcases.json).
Atmosphere is grouped into scattering/light,
clouds, then night sky with a complete accelerated solar cycle. Fractals is
deferred from the public site; its native project remains documented.

Internal and asset URLs are relative, so the same `dist/` works beneath a hosting
prefix. `SITE_ORIGIN` and `SITE_BASE` may be supplied to emit canonical metadata
for a chosen public endpoint; leave the origin unset for an unannounced preview.
Set `SITE_BASE` to the actual mount path when configuring a host's nested 404
fallback. The self-contained error page needs no relative stylesheet/script and
also works when opened directly as `404.html` in a review export.

The checked budgets are 250 KB per image, 8 MB per film and a conservative 600 KB
per-page bound for HTML, CSS, JavaScript and all full-size poster images. Responsive
image selection and lazy loading reduce the actual image load. Films use
`preload="none"` and begin on request; they are excluded from that image-page bound.
Third-party YouTube player resources are also outside this local-file bound.

Guardian is retired to [the SDF study](../studies/sdf/guardian/README.md). It is
unlisted in the public catalog; its old route is a retirement notice. Retained
media credits and capture identities remain unchanged.

## Simulation gallery and fluid lessons

The [scene and lesson map](src/data/fluids.ts) pairs Smoke, Fire and Explosion
in two and three dimensions. Water stays together below them. The home and
Demos overviews keep their curated selection. The gallery's Smoke 2D card
opens Bowed Plumes. Its contact inspection stays with the scene.

The lesson index at `/lessons/#fluids` leads to Flow, Curl, Buoyancy,
Combustion and Expansion. Viscosity and Flow in 3D branch from Flow.
[One lesson shell](src/components/FluidLesson.astro) generates the sticky
chapter list, mobile section menu, return link and pager. Canonical routes
live under `/lessons/fluids/`. The older Smoke 2D and Fire 2D URLs render
the same bodies with canonical links and working fragment targets.

From a demo, `?from=` carries a known scene ID through the chapters. Without
scripts or with an unknown ID, the link opens the study's default scene.
Check Fire 3D → Combustion → Curl → Fire 3D, the two branches from Flow,
browser Back, phone menus, keyboard controls and the old `#bowed-contact`
bookmark. The [gas scene recording notes](../docs/notes/fluid-gas-scenes.md)
cover the new native films and the two inspections of the Smoke 3D volume.

## Flow, viscosity and curl

The opening of Flow shows one plume at 3 seconds, after the source stops.
“Read the arrows” starts with advection. “Plume film” in the chapter menu
jumps to the recording, where the 1-second poster shows the source on.
The [capture notes](../studies/smoke_2d/pressure_projection/README.md) distinguish
that recording from the 5 × 5 teaching grid.

Keep the three pressure explanations above the before-and-after comparison.
The pressure slider holds time still, so both patches show the same dye
with different arrows. The next slider advances the dye three steps.

Before Navier–Stokes, `#viscosity` compares advection, viscosity and damping
for one step. The optional [three-step study](src/components/lessons/Viscosity.astro)
uses the [same row speeds](src/lib/velocity-rows.ts). Curl uses two specks
to explain local rotation and ends with the matched confinement films.
The extra rotational impulse in Bowed Plumes belongs to that scene.

For browser review, try all three pages at 320, 390 and 1440 pixels.
At 660 pixels and below, Trace and Sample show the old grid. Write shows
the new grid with the destination in the same spot. Check that the outlined
cell stays still as you switch steps. Wider layouts show both grids together.
If the controls fail to load, both grids and the completed write remain visible.

Follow the viscosity term to the inline example, switch between Start and One step,
then open the extended comparison and return directly to the equations.
The original `spin/#viscosity` bookmark should open the extended study or
offer a direct link with scripting disabled. Step with
the arrow keys, open a calculation by its fragment link and compare the two
dye patches at every step. Check that the films start on their labeled posters,
load only on demand, and keep the selected time when rotating a phone.
Starting a diagram while a film loads should leave the diagram playing.
With scripting disabled the pressure, dye and row comparisons use radio
controls, and the films use native players.

## Buoyancy

The [buoyancy lesson](src/components/lessons/Buoyancy.astro) follows
the curl lesson. Its [2D solver](src/lib/buoyancy.ts) runs at build time.
Both boxes have 108 × 120 cells, closed walls, a single initial warm patch
and no initial velocity. The only difference is the upward acceleration per
unit of normalized excess temperature, zero on the left and 0.04 cells per
step squared on the right. The patch has no continuing heat source. The
lesson isolates temperature feedback. The native [Fire 3D model](../projects/fluid/fire_3d/README.md)
also uses fuel, flame, soot, source velocities and expansion.

Each step backtraces the staggered velocity field, adds lift at horizontal
faces and projects the flow with red–black over-relaxation. The corrected
face velocities transport warmth by equal and opposite transfers. These
use a monotonized central slope limiter and two-stage Runge–Kutta substeps
with at most half a cell volume flowing out per substep. The 7 × 7 close-up
uses the same update with stronger lift. Its pale arrows show local velocity
increments before face averaging. Cyan arrows show the balanced velocity.

The [frame generator](src/lib/buoyancy-frames.ts) saves every other step
from 0 through 160 in an inline PNG atlas. It checks the passive run before
reusing its initial image. Each frame has a 9 × 10 sample of the projected
velocity with components rounded to hundredths of a cell per step.
Arrow length uses a square-root scale to keep the return flow visible.
The dashed circle marks the initial half-temperature contour.

Run `npm run verify` in this directory. The [numerical tests](tools/buoyancy.test.mjs)
check wall flux, balance, total warmth and the marked cell across the first
update. In a browser, start both runs, scrub to zero, toggle velocity and
compare Lift with Next lift. The return-flow link should stop the close-up
and reveal step 80 with velocity arrows. Without JavaScript, compare the
five stills and all five stages with the radio controls.

## Combustion and expansion

Continue from buoyancy to [combustion](src/components/lessons/Combustion.astro)
and [expansion](src/components/lessons/Expansion.astro). Each links to the
corresponding 2D comparison and a 3D film. These teaching simulations run in
model units and have separate inputs from the native projects. The 3D
[reaction shader](../projects/fluid/sim/pyro_3d/shaders/pyro_3d_combust.comp)
uses a smooth ignition range and additional material channels. The native
[divergence shader](../projects/fluid/sim/pyro_3d/shaders/pyro_3d_divergence.comp)
has its own mode-dependent expansion terms.

### What keeps a flame burning?

The [burner](src/lib/combustion.ts) starts with a warm patch in a closed
82 × 112 grid. A moving source near the floor adds fuel through step 100.
The heater is the reaction itself. Oxygen is implicit. At an excess
temperature of 0.02 or higher, a cell burns a quarter of its current fuel.
The same amount is added to its temperature in these units. All three fields
sample immediately after reaction, before lift and transport. Velocity
carries the remaining fuel and warmth. Each step cools the latter by 0.6%.
The three cells repeat the same reaction with everything else held still.

The [three fields](src/lib/combustion-frames.ts) record every other step
from 0 through 160. Left to right, blue shows remaining fuel up to 0.64,
orange shows temperature above ambient up to 1.7 and gold shows the amount
burned this step up to 0.14. Each uses its own fixed square root scale.
Each close-up reuses its full field at the same time. Its 15 × 11 crop
starts at (23, 2), measured from the lower left with zero-based indices.
The white squares mark the same cells at x = 29–31 and y = 6–8. The gas
passing through those cells changes. The squares stay fixed.

The guided replay shows steps 40–100 and pauses at the last addition
of fuel. At 40, all nine cells burn. By step 68, all are below ignition.
At 100 they hold 4.6 times as much fuel as at 40. The labels and reported
totals use the unrounded fields. Below one increment of the fuel scale
on average, the label reads “Trace of fuel”. The close-ups originally
replaced the temperature view, which made the loss of heat hard to check.
Showing all three fields under one slider keeps the evidence visible.

In an earlier trial the initial warmth moved out of reach of the fuel.
The resulting unlit pocket made it hard to distinguish a loss of ignition
from a cutoff. The lower source keeps the reaction near the floor. Extra
thermal diffusion blurred the curls, so this example uses transport and
cooling alone between reactions.

### Why does a fireball spread out?

Both [runs](src/lib/expansion.ts) start from the same warm gas marker
on a 96 × 120 grid, with the same buoyancy and open boundaries. Both use
zero exterior pressure. For steps 1 to 20 the right run asks for net
outflow per cell of 0.09 times the local marker. Otherwise the target is
zero. The projection subtracts the target from the measured divergence.
The 3 × 3 close-up reveals a single solved field with just the center
expanding, no buoyancy and no transport. Arrow length is proportional to
flow across the face. One share is 0.1 cell volumes per step.

The marker follows warm gas as it fills more cells. In conservative flux
form the update adds `m div(u)` to transport the intensive marker `m`.
Ambient inflow has marker zero. This is an illustrative volume source
without a compressible wave or a chemical reaction. The two
[recordings](src/lib/expansion-frames.ts) sample all 81 steps, with
velocity arrows on the same 12-cell spacing as buoyancy.

Run `npm run verify` for the reaction, conservation, open boundary,
flow split and recorded comparisons. In a browser, compare cutoff and
replay, change the left cell’s initial warmth at a fixed step, then
compare steps 20 and 21 at the lower rim of the right patch. Starting
either player pauses the other. Check keyboard, touch, reduced motion,
and the five stills and cell controls with scripts blocked.

## Content and assets

- `src/pages/`, `src/components/`, `src/layouts/`: presentation and canonical routes.
- `src/data/catalog.ts`: public copy/scopes and typed access to the content map.
- [Content map](../docs/notes/cubey-site-content-map.json): subject/demo identities,
  native owners, supported extension groups and editorial connections. Its
  variant lists remain editorial possibilities, not automatically generated UI.
- `media/manifest.json`: selected media, byte hashes, parent identities,
  attribution and capture references. All 27 active entries need native posters. Guardian media remains in the ledger as historical capture evidence.
- `media/receipts/`, `media/sources/`, `media/licenses/`: pinned current/historical
  capture inputs, model downloads and exact imported-asset notices.
- [Selected media and attribution](media/README.md): ledger semantics and the
  imported model notice index.
- `public/media/`: tracked WebP derivatives and silent native MP4 films.
- `public/scripts/media.js`: ordinary players, scene comparisons and the matched
  material-film viewer.
- `src/pages/demos/sdf/inside-a-solid.astro`, `public/styles/sdf-story.css` and
  `public/scripts/sdf-story.js`: the first detailed SDF chapter and its figures.

Original media retains Cubey's MIT policy. Imported assets keep their own licenses
and authors, surfaced at `/credits/` and beside imported examples. The old Damaged
Helmet composite is not used in this site. Historical media is not relabelled as
a current-head renderer result: selection and capture identities remain separate.

The one-time editorial importer requires Python 3; poster imports also use the
installed site image dependency (Sharp), while film imports use FFmpeg/ffprobe
for inspection and preview encoding. Importing a film with `--entry` and
`--role film` stages the full film and its preview first,
then publishes the selected media and ledgers together. A preview failure leaves
the previous selected film/preview ledger in place. This importer is not part of
the build:

```sh
python3 site/tools/import-media.py asset-name path/to/native.png \
  --entry demo-id --role poster --caption 'What this capture shows.' \
  --recipe site/media/receipts/capture-name.json

python3 site/tools/import-media.py demo-film path/to/native-film.mp4 \
  --entry demo-id --role film --caption 'What this film shows.' \
  --revision 0123456789abcdef
```

Run it from the repository root. Native capture/reproduction is a separate engine
workflow; follow the referenced guide/recipe and preserve successful outputs.

## GitHub Pages publication

[The Pages workflow](../.github/workflows/site.yml) installs locked dependencies,
runs `npm run verify`, and uploads only `site/dist/`. Selected images and films
are served alongside the HTML; GitHub attachment uploads are unnecessary.
The endpoint inherits the account's existing `dev.byebyebryan.com` Pages domain
and uses the `/cubey/` project path. The workflow reads the origin and base path
from Pages rather than changing the account domain or adding a separate CNAME.

Pushes to `main` that change the site, content map, material catalog, glTF extension
contract, or workflow build and deploy automatically. Pull requests run the same checks and
build without deploying. `workflow_dispatch` on `main` republishes the current
source when needed. The workflow uses Node 26.12.1; local builds also support the
minimum version above.

The public `/metadata/deployment.json` records the source commit and workflow run;
`/metadata/media.json` records selected media identities. Check these and the
actual served pages/media after publishing. The host should return `video/mp4`
for films and support byte-range requests for partial downloads and seeking.
Native source/capture qualification remains separate from site publication.

The implementation progress/evidence record is
[here](../docs/notes/cubey-site-implementation-progress.md). The
[implementation brief](../docs/notes/cubey-site-plan.md) and
[structure](../docs/notes/cubey-site-structure.md) retain the reviewed intent.

## Discovery and page counts

[Public routes](src/lib/discovery.ts) define the sitemap, project-owned
share posters and fixed page counters. Social JPEGs are encoded from the
approved media ledger at build time. Running the verification command with
`SITE_ORIGIN=https://dev.byebyebryan.com SITE_BASE=/cubey/` also checks the
sitemap against generated pages and poster files.

Old fluid lessons use their current canonical page and counter. The Guardian
retirement notice remains available at its old URL and stays out of search.
The [production counter](public/scripts/counts.js) sends a fixed page code
without a URL, cookie, referrer or viewer ID. It skips previews, embeds, GPC
and DNT. No hover, media playback, lesson step or simulation state is counted.
