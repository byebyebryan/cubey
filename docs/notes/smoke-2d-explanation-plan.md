# Smoke 2D visual explanation

[Smoke 2D lesson](https://dev.byebyebryan.com/cubey/demos/simulation/smoke-2d/) · December 7, 2026

Teach a common grid-based time step for incompressible flow, then use Cubey as
the worked example. Start with three grid cells. Follow the velocity field, then balance it.
Place each single-plume recording after its mechanism. The equations and
Bowed Plumes showcase follow the lesson.

## Lesson storyboard

| Beat | What the reader sees | What the reader learns |
| --- | --- | --- |
| Read the grid | A still crop shows dyed and clear cells with arrows at their centers. | Grid cells store samples. Tint shows dye and the arrow gives the fluid’s speed and direction. |
| The flow carries dye | A dye patch moves through a held 7 × 5 velocity field. A small tracer follows the local arrow across three steps. | Velocity describes the flow. The field can stay steady while the dye moves. |
| The flow carries velocity, too | The pattern of arrows shifts from the same starting field. The outlined cell stays in place and its arrow turns from down-right to up-right. | Fluid also carries its velocity, so the arrow at a fixed location can change as different fluid arrives. |
| Why the solver traces backward | Step through **Trace**, **Sample**, and **Write** with the previous and new grids visible. Ring the four samples on the old grid, then reveal all values on the new grid. | The solver reads between old centers by blending nearby values. Starting at a new center gives it a fixed place to write the result. |
| Watch the flow carry dye | Play the native plume beside the same run with densely sampled arrows. | The surrounding clear fluid moves too. |
| One fluid time step | Compare the same cell across two pressure estimates and the final velocity correction. | Advection and the source give an intermediate velocity. Pressure iterations hold that flow fixed. The corrected field carries the fluid into the next step. |
| Balance the flow | Hold one tick and one outlined cell through **Measure**, **Pass 1**, **Pass 2**, **Apply**, and **Check**. | Jacobi revises the pressure until the shared-edge velocities can be corrected together. |
| Check the correction in the plume | A locator follows the dye head in a stationary overview. Magnified before and after views follow the same cells at each instant. | Remeasuring divergence shows where the corrected velocity better balances the flow. |

### Use one starting field

Keep the same lattice and arrow scale across the examples. Play or scrub
the first two sequences with whole-step controls. Show the tracer only in
the held-field example. Present the lookup as three parts of one update.

Use screen coordinates in grid units, with integer pairs denoting cell centers
and positive vertical velocity pointing down. The field moves steadily right
and changes vertical direction across the grid. In the held field, the dot
starts at `(1.65, 3.20)` and re-samples at each landing, moving through
`(2.50, 2.6575)`, `(3.35, 2.4125)`, and `(4.20, 2.465)`. Transport the dye
in the held field from its previous samples on each step. When the velocity
field also updates, its vertical component at the outlined cell `(4, 2)`
changes from `+0.28` to `−0.61` over three semi-Lagrangian updates.

The lookup shows the update from time 2 to 3. For the outlined destination
at `(4, 2)`, use the velocity at that location on grid 2 to estimate the
departure point `(3.15, 2.315)`. Bilinear interpolation of the four surrounding
old samples supplies the dye and velocity written there at time 3. Reveal
the whole new grid together since every destination reads the same snapshot.
The static version shows both grids, the trace and its four old samples.
[Advection fixture and sampler](../../site/public/scripts/advection-grid.js)

Connect the white dot’s forward path to the fixed grid before the lookup
controls. A forward method needs a rule for distributing old samples among
new cells. Cubey’s predictor starts at each new center and samples upstream.
Keep the weighted forward alternative and the 1.4-cell Courant example in the
expandable math. The one-cell limit applies to first-order explicit upwind in
that example. The bilinear prediction stays within each component’s sampled
range. Long steps can still miss bends, and repeated interpolation blurs detail.

### Projection and the native recordings

Use one 5 × 5 teaching patch with a fixed-zero pressure rim. Initially C
receives 1.35 from below and sends out zero. With every velocity held fixed,
its pressure goes from zero to +0.3375 on pass 1 and +0.253125 on pass 2.
The right neighbor reads C’s previous estimate and rises to +0.084375.
All nine interior cells update independently from the previous pressure grid.
After 32 passes, apply the pressure differences on all shared faces once.
The shared edge receives a downward correction of about 0.61. C receives
0.74 from below and sends 0.74 out along its other three edges, rounded.
[Pressure illustration](../../site/src/components/PressureStep.astro) ·
[GPU reads, writes and swaps](../../site/src/components/PressureJacobi.astro) ·
[Pressure derivation](../../site/src/components/PressureMath.astro)

The 1,024 × 1,024 Bowed Plumes example performs 41,943,040 logical pressure
writes over 40 passes. A separate retained windowed run at 320 × 180 output
on an RTX 5070 Ti averaged 0.375 ms for pressure and 0.035 ms for applying
the correction across 22 GPU samples. The timings describe the run recorded
in `outputs/repo-review/refinement-implementation-77gqbg/native-sync/smoke_2d-off.summary.txt`.

In the native comparison, both zoomed divergence views use the same crop and
signed color scale. Their locator tracks the dye head inside a stationary
overview. Around 4.5 seconds, compare the fine marks on the plume shoulders.
The after view remeasures divergence from the corrected velocity. In the
earlier dye recording the velocity overlay samples 20 positions per axis
across the full domain, about ten columns across the visible crop.

The first prototype froze Bowed Plumes at contact. A single frame obscured
how the flow changes, and the collision brings two dye sources and an authored
rotational impulse into the same patch. The first comparison remains as an
appendix with the showcase film. It measures one solver step at tick 110.
[Single-plume motion receipt](../../site/media/receipts/smoke-2d-single-plume.json) ·
[Contact-frame receipt](../../site/media/receipts/smoke-2d-pressure.json) ·
[Reproduction](../../studies/smoke_2d/pressure_projection/README.md)

> Watch the dye keep rising after the source switches off. The arrows show
> why. The fluid is still moving, and it carries dye with it.

### From two specks to a rolling plume

The equations link to a [companion lesson](../../site/src/pages/demos/simulation/smoke-2d/spin.astro).
Follow a center dot moving one square right per step in both grids. When the rows move together, the specks keep pace with the dot and local spin is zero. With a faster upper row, the upper speck gains half a square on the dot per step and the lower speck falls half a square behind. Draw one teal semicircle about the dot, from the lower half of the gold connector to a solid arrowhead on the upper half. Rotate it with the connector. Its sweep shows the sense of spin. The upright grid lines give a reference for reading the connector’s tilt. For this linear shear with zero vertical speed, half the curl gives 0.25 radians per step clockwise. The gold connector also stretches, so its accumulated tilt is a different measurement.

Use whole-step sliders and finite playback for the specks, the confinement grid and the viscosity comparison. Native step choices keep all three interactive when scripting is unavailable.

Carry that observation into the right shoulder of the native plume. Two horizontally separated specks rise at different speeds. At 3 seconds, match the shoulder in the dye to the red band in the curl view. The solver measures curl from four neighboring velocities. The native row coordinate increases downward, so the displayed sign differs from the teaching example’s upward-positive axis. Curl is captured after injection and before confinement. Dye is rendered at the end of that tick.

Before the confinement film, follow one illustrated swirl through a velocity update. Mark C on its upper-left edge and keep the core in the same place at every slider stop. The four neighbor cells report only spin strength. Outline left and right first (1 to 3), then top and bottom (1 to 3). Together these measurements point down-right toward stronger spin. Return to the circle through C to show the teal push along its tangent. Reversing the swirl reverses the flow, C’s signed curl and the push together. The sampled strengths and the gold direction stay fixed. At the last stop, extend the old velocity arrow by the calculated change. The drawing uses native grid axes and the shader’s normalization and weak-curl gate. Earlier trials put signed arrows on all four neighbors and let the reader flip one. Those controls made the neighbor look like the source of the push. [Grid illustration](../../site/src/components/ConfinementGrid.astro)

At 4.5 seconds in the second film, compare the small rolls at the same shoulder in two synchronized runs with confinement strength 0 and 5. The force changes velocity, pressure projection balances it, and the next advection step moves the dye. In uniform shear the magnitude of curl is constant and this force vanishes in the interior. [Recording receipt](../../site/media/receipts/smoke-2d-vorticity.json)

The viscosity link in the equations opens a separate comparison on the same page. An initially moving row shares momentum with its still neighbors. One illustrative step with diffusion factor 0.2 gives speeds 0.2, 0.6 and 0.2. Under local damping with factor 0.8, only the middle row moves. The diagrams can be stepped through three updates. The native Smoke 2D fixture uses local damping and omits a physical viscosity solve.

### Lesson acceptance checks

- Verify that the tracer and dye move while the arrows hold, then track the
  whole field and the outlined cell across three velocity updates.
- Check the sampled velocities, the advancing dye, the self-advection
  updates, and the four sample weights for the illustrated destination.
- Render captioned final views with JavaScript unavailable. Verify
  keyboard controls, discrete frames, reduced motion, and layout at
  320, 390, and 1440 pixels. Check that each native recording follows its mechanism and that the mobile
  projection clip shows the overview above both close-ups.
- Run the site verification gate and check the local preview from Snap.
- Ask a first-time reader to predict the tracer’s next move, show where an
  arrow changed at a fixed location, and explain how a different destination
  cell would get its new value.
- In the spin companion, ask which speck will pull ahead, then have the
  reader locate the matching turn in the curl film. In the confinement grid,
  reverse the swirl and ask which arrow changes direction. In the ribbon
  comparison, ask which update can set a still row moving.

The local build passed the site gate and Chromium checks at 320, 390, and
1440 pixels. Snap received the built page, scripts, and styles by byte match,
and all three advection and projection MP4s served byte ranges. The spin
companion also supports keyboard stepping without JavaScript in all three diagrams.
Snap fetched both comparison films and their posters by byte match and decoded
the films from the preview. The first-time reader check is still open.

## How the explanation should feel

- **Illustrations show one idea at a time.** Use a small grid with arrows to show
  flow into and out of a patch. Put the sign and meaning next to the arrows.
  Keep the same symbols and visual conventions when the real field appears.
- **Animation shows what changes.** Let the reader play or step through the
  mechanism with a fixed crop, then watch for it in the native debug films.
  Keep a readable still for each important state. A before-and-after can show
  two stages of one solver tick, even though the simulation clock stays still.
- **Debug views show what Cubey computed.** Match the scene, tick and crop.
  Give quantities a legend with a marked zero where relevant. Use one signed
  scale across a comparison, with labels or contours that still work without
  color. Label diagrams, native captures, and overlays derived from native data.
- **Put the math beside the visual it explains.** Keep the main captions short.
  Make the equation, definitions and derivation available adjacent to the figure
  so the reader can follow the full argument from motion to implementation.

## From a time step to the equations

Show the constant-density, incompressible equations in full. Introduce each term
with a visual and bring them together in a single figure the reader can revisit.
Here, $\mathbf{u}$ is fluid velocity, $p$ is pressure, $\rho$ is the constant
fluid density, $\nu$ is kinematic viscosity, and $\mathbf{f}$ is applied
acceleration. In 2D, the velocity has an $x$ and a $y$ component.

$$
\partial_t\mathbf{u} + (\mathbf{u}\cdot\nabla)\mathbf{u}
= -\frac{1}{\rho}\nabla p + \nu\nabla^2\mathbf{u} + \mathbf{f},
\qquad \nabla\cdot\mathbf{u}=0.
$$

| What to show | What it explains |
| --- | --- |
| A held velocity field carrying dye, followed by evolving arrows and one destination lookup | The material derivative follows a parcel. During isolated velocity advection, $\partial_t\mathbf{u} + (\mathbf{u}\cdot\nabla)\mathbf{u} = 0$, so the parcel keeps its velocity while velocity at a fixed cell can change. |
| An overlay at the moment of contact | The authored sources add dye and momentum, and a brief dye-free rotational impulse turns the wakes. Use this to introduce forcing and distinguish the later curl and vorticity-confinement passes. |
| A small animated shear layer in an illustration | Viscosity diffuses momentum and smooths differences between neighboring velocities. Cubey's current Smoke 2D step uses advection with correction, clamping and fade. It has no separate physical viscosity solve. |
| Arrows entering and leaving a marked patch, followed by a native before-and-after | Divergence measures the local imbalance. Pressure differences change the velocity so inflow and outflow come closer to balancing. |

Beside self-advection, connect the fixed-cell arrow changes to the
material derivative. During the transport-only step, a parcel moves with
$d\mathbf{X}/dt = \mathbf{u}$, and its dye concentration $c$ and velocity satisfy $Dc/Dt = 0$
and $D\mathbf{u}/Dt = 0$. The disclosure beside the lookup explains how
the departure point gives a sample for the new grid.
[Advection calculations](../../site/src/components/AdvectionMath.astro) ·
[Navier–Stokes equation card](../../site/src/components/SmokeEquations.astro)

The pressure figure can carry the first derivation. Call the intermediate
velocity $\mathbf{u}^*$ and define $q=\Delta t\,p/\rho$ for the continuum
step. The correction is $\mathbf{u}^{n+1}=\mathbf{u}^*-\nabla q$.
Taking its divergence and imposing the zero-divergence target gives
$\nabla^2q=\nabla\cdot\mathbf{u}^*$. Put the discrete version beside the
native views. Cubey stores dye and both velocity components at cell centers,
uses centered differences for divergence and the gradient, and iterates a
five-point pressure stencil. Show one neighbor update, explain the grid-edge
rules, and report the divergence that remains after correction. Label the
native pressure field in solver units.
[GPU Gems chapter on the equations and projection](https://developer.nvidia.com/gpugems/gpugems/part-vi-beyond-triangles/chapter-38-fast-fluid-dynamics-simulation-gpu) ·
[Native Smoke 2D guide](../../projects/fluid/smoke_2d/README.md) ·
[Pressure stencil](../../projects/fluid/sim/smoke_2d/shaders/smoke_2d_pressure.comp) ·
[Projection shader](../../projects/fluid/sim/smoke_2d/shaders/smoke_2d_projection.comp)

## Contact-frame appendix

The original storyboard follows one Bowed Plumes contact tick.
[Smoke 2D showcase](https://dev.byebyebryan.com/cubey/demos/simulation/smoke-2d/)

| Beat | Picture | Reader-facing copy |
| --- | --- | --- |
| Pause at contact | Freeze the native dye view and mark a patch. Reveal velocity arrows in that same patch. | Look at the flow coming into this patch. Where can it go? |
| Measure | Sketch the flow across the four sides of a patch, then reveal the native divergence map before projection. | More flow enters than leaves here. The divergence is negative. |
| Correct | Reveal solver pressure and show a few arrows for the velocity correction. Match the crop throughout. | Pressure differences turn and resize the velocity arrows. |
| Compare | Show divergence before and after side by side on the same signed scale. | Compare the same patch again after the correction. |

In the divergence illustration, equal-length arrows represent equal flow
across each side. This gives the reader a sign key before the field appears.

```text
       ↓                   ↓                   ↑
    ┌─────┐             ┌─────┐             ┌─────┐
 →  │     │  ←       →  │     │  →       ←  │     │  →
    └─────┘             └─────┘             └─────┘
       ↑                   ↓                   ↓
   Net inflow          Balanced           Net outflow
       −                   0                   +
```

Reuse the existing dye film and capture the built-in velocity, divergence, and
pressure views for the first layout. The native divergence view reads the
buffer written **before** projection. For the final comparison, capture
velocity on either side of projection at the same tick. Use the samples for
the arrows and recompute post-projection divergence with the same stencil and
edge convention. Measure a few contact ticks at the published grid and select
one where the correction is legible on a shared scale. Save the run settings,
exact tick, and the field values behind the marked patch. Choose the patch and
the final wording from those fields. [Native pass order](../../projects/fluid/sim/smoke_2d/smoke_2d_commands.cpp) ·
[Divergence stencil](../../projects/fluid/sim/smoke_2d/shaders/smoke_2d_divergence.comp) ·
[Bowed Plumes capture receipt](../../site/media/receipts/smoke-2d-bowed-plumes.json)

The contact-frame comparison should work at phone width and with stills
alone. A reader should be able to point to the same patch in both divergence
views and explain what changed.
The same visual language can carry into Water 2D, where particles carry the
liquid and a staggered grid supports the pressure solve.
[Water 2D native guide](../../projects/fluid/water_2d/README.md)
