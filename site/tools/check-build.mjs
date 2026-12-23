import {readFileSync,readdirSync,existsSync,writeFileSync} from 'node:fs';
import {resolve,dirname,extname} from 'node:path';
import {fileURLToPath} from 'node:url';
import ts from 'typescript';
import { plume } from '../src/lib/buoyancy.ts';
import { burner } from '../src/lib/combustion.ts';
import { fuelPatch } from '../src/lib/combustion-frames.ts';
import { pulse } from '../src/lib/expansion.ts';
const site=resolve(dirname(fileURLToPath(import.meta.url)),'..');
const dist=resolve(site,'dist');
const files=readdirSync(dist,{recursive:true}).filter(p=>p.endsWith('.html'));
const errors=[];let refs=0;const loadingBounds=[];
const pages=new Map(files.map(p=>[p,readFileSync(resolve(dist,p),'utf8')]));
// Check the actual publication output, including the six legacy lesson URLs.
// The same content must still work under a local, arbitrary mount below.
const sitemap = readFileSync(resolve(dist,'sitemap.xml'),'utf8');
const locations = [...sitemap.matchAll(/<loc>([^<]+)<\/loc>/g)].map(m => m[1]);
if (!locations.length || new Set(locations).size !== locations.length) errors.push('Empty or duplicate sitemap entries');
if (process.env.SITE_ORIGIN) {
  const base = new URL((process.env.SITE_BASE || '/').replace(/\/?$/, '/'), process.env.SITE_ORIGIN);
  const eligible = new Set();
  const codes = new Map();
  for (const [file,html] of pages) {
    const page = new URL(file.replace(/index\.html$/, ''),base).href;
    const canonical = html.match(/rel="canonical" href="([^"]+)"/)?.[1];
    if (html.includes('name="robots" content="noindex"')) {
      if (locations.includes(page)) errors.push(file + ': excluded page in sitemap');
      continue;
    }
    const code = html.match(/data-code="([^"]+)"/)?.[1];
    const poster = html.match(/property="og:image" content="([^"]+)"/)?.[1];
    if (!canonical || !locations.includes(canonical)) errors.push(file + ': missing public canonical');
    if (!code || (codes.has(code) && codes.get(code) !== canonical)) errors.push(file + ': ambiguous counter');
    codes.set(code, canonical);
    if (!poster || !poster.startsWith(base.href + 'social/') || !existsSync(resolve(dist, poster.slice(base.href.length)))) {
      errors.push(file + ': missing share poster');
    }
    if (canonical === page) eligible.add(page);
  }
  if (eligible.size !== locations.length || locations.some(url => !eligible.has(url))) {
    errors.push('Sitemap must contain only self-canonical public pages');
  }
}
const prefix='/mounted/cubey/';
for(const [name,html] of pages){
  const initialAssets=new Set();
  if((html.match(/<h1(?:\s|>)/g)||[]).length!==1)errors.push(`${name}: needs exactly one main heading`);
  if(/LAYOUT PLACEHOLDER|DESIGN MOCKUP|Choose a scene|localhost:|starship:|outputs\/cubey-site/i.test(html))errors.push(`${name}: development content leaked`);
  const ids=[...html.matchAll(/\sid="([^"]+)"/g)].map(m=>m[1]);
  if(new Set(ids).size!==ids.length)errors.push(`${name}: duplicate anchor IDs`);
  for(const match of html.matchAll(/\s(href|src|poster|data-image|data-mesh|data-sdf|data-rt|data-poster|data-src)="([^"]+)"/g)){
    const value=match[2].replaceAll('&amp;','&');
    if(/^(?:https?:|mailto:|data:)/.test(value))continue;
    refs++;
    if(value.startsWith('/'))errors.push(`${name}: non-portable absolute URL ${value}`);
    const pageRoute=name.endsWith('index.html')?name.slice(0,-10):name;
    const url=new URL(value,'https://static.test'+prefix+pageRoute);
    if(!url.pathname.startsWith(prefix)){errors.push(`${name}: escapes hosting prefix ${value}`);continue;}
    let target=decodeURIComponent(url.pathname.slice(prefix.length));
    if(!target)target='index.html';
    else if(target.endsWith('/')||!extname(target))target+=(target.endsWith('/')?'':'/')+'index.html';
    if(!existsSync(resolve(dist,target))){errors.push(`${name}: broken URL ${value}`);continue;}
    const tag=html.slice(html.lastIndexOf('<',match.index),match.index).match(/^<([a-zA-Z]+)/)?.[1];
    const embedded=match[1]==='src'||match[1]==='poster'||(match[1]==='href'&&tag==='link');
    if(embedded&&['.css','.js','.webp','.png','.svg'].includes(extname(target)))initialAssets.add(target);
    if(url.hash&&target.endsWith('.html')){
      const targetHTML=pages.get(target)||readFileSync(resolve(dist,target),'utf8');
      if(!targetHTML.includes(`id="${decodeURIComponent(url.hash.slice(1))}"`))errors.push(`${name}: missing anchor ${value}`);
    }
  }
  for(const video of html.matchAll(/<video\b[^>]*>/g)){
    const tag=video[0],preview=/\bdata-hover-clip\b/.test(tag);
    if(!tag.includes('preload="none"')||/\bautoplay\b/.test(tag)||(!preview&&/\bloop\b/.test(tag)))errors.push(`${name}: unexpected eager/autoplay/looping film`);
    if(preview&&(!/\bmuted\b/.test(tag)||!/\bplaysinline\b/.test(tag)||/\bcontrols\b/.test(tag)))errors.push(`${name}: hover preview must be silent and separate from native controls`);
  }
  if(/<a\b[^>]*>(?:(?!<\/a>)[\s\S])*?<video\b/.test(html))errors.push(`${name}: native player nested in a navigation link`);
  if(/demos\/fractals|Fractal field/.test(html))errors.push(`${name}: deferred fractals leaked into the public showcase`);
  for(const image of html.matchAll(/<img\b[^>]*>/g))if(!/\balt(?:\s|=|>)/.test(image[0])||!/\bwidth=/.test(image[0])||!/\bheight=/.test(image[0]))errors.push(`${name}: image lacks accessible text/dimensions`);
  // The lesson shares playback controls and grid models through ES modules.
  // Follow imports as well as <script> tags. The Set visits each module once.
  for (const asset of initialAssets) {
    if (!asset.endsWith('.js')) continue;
    const script = readFileSync(resolve(dist, asset), 'utf8');
    for (const { fileName } of ts.preProcessFile(script).importedFiles) {
      refs++;
      const url = new URL(fileName, 'https://static.test' + prefix + asset);
      const dependency = url.pathname.slice(prefix.length);
      if (!fileName.startsWith('.') || !url.pathname.startsWith(prefix) || !existsSync(resolve(dist, dependency))) {
        errors.push(`${asset}: missing or non-portable browser module ${fileName}`);
      } else initialAssets.add(dependency);
    }
  }
  const bound=Buffer.byteLength(html)+[...initialAssets].reduce((sum,p)=>sum+readFileSync(resolve(dist,p)).length,0);
  loadingBounds.push({page:name,bytes:bound});
  if(bound>600_000)errors.push(`${name}: HTML/styles/scripts/all maximum-size poster images exceed 600 KB budget`);
}
for(const name of ['index.html','demos/index.html','demos/simulation/index.html','demos/sdf/index.html'])if(!pages.get(name)?.includes('<video '))errors.push(`${name}: overview has no playable film`);

function sectionMarkup(page, id) {
  return pages.get(page)?.match(new RegExp(`<section\\b[^>]*\\bid="${id}"[^>]*>([\\s\\S]*?)<\\/section>`))?.[1] ?? '';
}

const pairedSimulation = ['fire-3d', 'explosion-3d', 'water-3d', 'shallow-water'];
const gasIds = ['smoke-2d', 'smoke-3d', 'fire-2d', 'fire-3d', 'explosion-2d', 'explosion-3d'];
const waterIds = ['water-2d', 'shallow-water', 'water-3d'];
const smokePage = 'lessons/fluids/flow/index.html';
const smokeLesson = pages.get(smokePage) ?? '';
const lessonOrder = [
  'smoke-2d-single-plume-source-off.webp', 'id="advection-step-title"', 'class="advection-grid-key"',
  'data-advection-timeline="tracer"', 'data-advection-timeline="transport"',
  'data-advection-lookup', 'id="source"', 'id="forcing"', 'id="pressure-step-title"', 'data-pressure-station',
  'id="pressure-frames"', 'id="jacobi"', 'id="pressure-jacobi-title"', 'id="pressure-calculation"',
  'class="projection-result"', 'id="flow-before-rim"', 'id="flow-after-rim"',
  'id="carry"', 'id="dye-frames"', 'id="first-lookup"', 'id="plume-flow-title"', 'id="plume-application-title"',
  'id="viscosity"', 'id="row-frames"', 'class="row-study-link" href="../viscosity/"', 'id="navier-stokes"',
  'class="study-next" href="../curl/"',
].map(marker => smokeLesson.indexOf(marker));
if (lessonOrder.some((position, i) => position < 0 || (i > 0 && position <= lessonOrder[i - 1]))) {
  errors.push('In Flow, keep the corrected arrows next to the dye step, viscosity before the equations and curl at the end.');
}
const opening = smokeLesson.match(/<header class="lesson-opening">([\s\S]*?)<\/header>/)?.[1] ?? '';
const chapters = smokeLesson.match(/<nav class="lesson-contents"[^>]*>([\s\S]*?)<\/nav>/)?.[1] ?? '';
if (!opening.includes('href="#advection"') || !chapters.includes('href="#plume"')) {
  errors.push('Start the Smoke 2D lesson at the advection grid and keep the plume film in the chapter menu.');
}
const lookup = sectionMarkup(smokePage, 'advection-lookup-title');
const lookupSteps = [...lookup.matchAll(/data-lookup-button="([^"]+)"/g)].map(match => match[1]);
if (lookupSteps.join(' ') !== 'trace sample write' || !lookup.includes('data-lookup-controls hidden') ||
    !lookup.includes('data-lookup-input') || !lookup.includes('data-lookup-output') ||
    !lookup.includes('data-lookup-note="write" aria-hidden="false"')) {
  errors.push('The backtrace needs three controls and both grids with the final write visible before scripting starts.');
}
const spinLesson = pages.get('lessons/fluids/curl/index.html') ?? '';
const spinOrder = ['spin-center', 'curl', 'confinement-grid', 'prediction', 'confinement']
  .map(id => spinLesson.indexOf(`id="${id}"`));
if (spinOrder.some((position, i) => position < 0 || (i > 0 && position <= spinOrder[i - 1]))) {
  errors.push('Revisit the two specks after the confinement grid and before the native on/off comparison.');
}
const viscosityLesson = pages.get('lessons/fluids/viscosity/index.html') ?? '';
if (!smokeLesson.includes('class="study-next" href="../curl/"') ||
    !sectionMarkup(smokePage, 'navier-stokes').includes('href="#viscosity"') ||
    !viscosityLesson.includes('href="../flow/#viscosity"') || !viscosityLesson.includes('href="../flow/#navier-stokes"')) {
  errors.push('Link viscosity to the one-step illustration and let the three-step study resume at the equations.');
}
const rowComparison = sectionMarkup(smokePage, 'viscosity');
if (!rowComparison.includes('name="row-time" value="0" checked') || !rowComparison.includes('name="row-time" value="1"') ||
    (rowComparison.match(/class="diffusion-grid"/g) ?? []).length !== 6 ||
    (rowComparison.match(/class="diffusion-row just-moving"/g) ?? []).length !== 2) {
  errors.push('The one-step comparison needs both states of all three grids and two newly moving rows.');
}
const oldBookmark = spinLesson.match(/<a\b[^>]*\bid="viscosity"[^>]*>/)?.[0] ?? '';
if (spinLesson.includes('id="diffusion-frames"') || spinLesson.includes('href="#viscosity"') ||
    !oldBookmark.includes('data-moved-study') || !oldBookmark.includes('href="../viscosity/"')) {
  errors.push('End the curl study with the confinement comparison and preserve the old viscosity bookmark.');
}
for (const [id, html] of [['flow', smokeLesson], ['projection', smokeLesson], ['curl', spinLesson], ['confinement', spinLesson]]) {
  const figure = html.match(new RegExp(`<figure\\b[^>]*data-plume-film="${id}"[^>]*>([\\s\\S]*?)</figure>`))?.[1] || '';
  if (!figure.includes('smoke-2d-single-plume-' + id + '.mp4') || !figure.includes('<video controls') ||
      !figure.includes('data-film-controls hidden') || !figure.includes('data-seek=')) {
    errors.push(`Smoke 2D needs its native ${id} recording with cue controls and a native fallback.`);
  }
}
if (!smokeLesson.includes('smoke-2d-single-plume-projection-mobile.mp4')) errors.push('Missing phone projection film.');
const buoyancy = pages.get('lessons/fluids/buoyancy/index.html') ?? '';
const combustion = pages.get('lessons/fluids/combustion/index.html') ?? '';
const expansion = pages.get('lessons/fluids/expansion/index.html') ?? '';
if (!spinLesson.includes('href="../buoyancy/"') || !buoyancy.includes('href="../flow/#source"') ||
    !buoyancy.includes('href="../combustion/"') || !combustion.includes('href="../buoyancy/#first-step"') ||
    !combustion.includes('href="../../../demos/simulation/fire-3d/"')) {
  errors.push('Link curl to buoyancy, buoyancy to combustion and combustion to Fire 3D.');
}
if (!combustion.includes('href="../expansion/"') || !expansion.includes('href="../../../demos/simulation/explosion-3d/"') ||
    !pages.get('demos/simulation/fire-3d/index.html')?.includes('href="../../../lessons/fluids/combustion/?from=fire-3d"') ||
    !pages.get('demos/simulation/explosion-3d/index.html')?.includes('href="../../../lessons/fluids/expansion/?from=explosion-3d"')) {
  errors.push('Connect the two Fire 2D studies to the corresponding 3D films in both directions.');
}
const burnStills = [...combustion.matchAll(/name="burn-step"[^>]*value="(\d+)"/g)].map(m => +m[1]);
if ((combustion.match(/data:image\/png;base64,/g) ?? []).length !== 3 ||
    (combustion.match(/class="fire-detail"/g) ?? []).length !== 3 ||
    [...combustion.matchAll(/class="fire-column" data-field="(\w+)"/g)].map(m => m[1]).join() !== 'fuel,heat,burn' ||
    !combustion.includes(`data-compare-at="${fuelPatch.compareAt}"`) ||
    !combustion.includes(`data-cutoff="${burner.lastFeed}"`) || !combustion.includes('data-playback hidden') ||
    !combustion.includes('data-watch-cut') || burnStills.join() !== [0, fuelPatch.compareAt, burner.lastFeed, 120, burner.steps].join()) {
  errors.push('Keep all three combustion fields, the fuel close-up, the fuel cutoff and the five linked stills on one timeline.');
}
const stills = [...buoyancy.matchAll(/name="plume-step"[^>]*value="(\d+)"/g)];
const vectors = JSON.parse(buoyancy.match(/data-vectors="([^"]+)"/)?.[1] ?? '[]');
const spacing = Number(buoyancy.match(/data-spacing="(\d+)"/)?.[1]);
if (!buoyancy.includes('data:image/png;base64,') || !buoyancy.includes('data-playback hidden') ||
    stills.length !== 5 || stills.some((m, i) => Number(m[1]) !== i * plume.steps / 4) ||
    vectors.length !== plume.steps / plume.outputEvery + 1 ||
    vectors.some(row => row.length !== 2 * plume.width * plume.height / spacing ** 2)) {
  errors.push('Keep temperature, velocity samples and the five no-script stops on the same buoyancy timeline.');
}
const pulseStills = [...expansion.matchAll(/name="pulse-step"[^>]*value="(\d+)"/g)];
const pulseVectors = [...expansion.matchAll(/data-vectors="([^"]+)"/g)].map(match => JSON.parse(match[1]));
const pitch = Number(expansion.match(/data-spacing="(\d+)"/)?.[1]);
if ((expansion.match(/data:image\/png;base64,/g) ?? []).length !== 2 ||
    pulseStills.length !== 5 || pulseStills.some((m, i) => Number(m[1]) !== i * pulse.steps / 4) ||
    pulseVectors.length !== 2 || pulseVectors.some(frames => frames.length !== pulse.steps + 1 ||
      frames.some(row => row.length !== 2 * pulse.width * pulse.height / pitch ** 2)) ||
    ![pulse.duration, pulse.duration + 1].every(tick => expansion.includes(`data-return-flow="${tick}"`))) {
  errors.push('Keep the expansion pair, velocity fields and two stops bracketing the end of expansion in sync.');
}
for (const [html, name, last] of [
  [smokeLesson, 'pressure-frames', 4], [smokeLesson, 'dye-frames', 3],
  [viscosityLesson, 'diffusion-frames', 3], [buoyancy, 'lift-frames', 4],
  [combustion, 'reaction-frames', 4], [expansion, 'expansion-frames', 2],
]) {
  const steps = [...html.matchAll(new RegExp(`name="${name}-time" value="(\\d+)"`, 'g'))];
  if (steps.length !== last + 1 || steps.some((match, i) => +match[1] !== i)) {
    errors.push(`${name} must have a complete fallback for readers without JavaScript.`);
  }
}
const simulationPage = 'demos/simulation/index.html';
for (const [page, section, expected] of [
  ['index.html', 'simulation-lineup', pairedSimulation],
  ['demos/index.html', 'simulation-lineup', pairedSimulation],
  [simulationPage, 'simulation-lineup', gasIds],
  [simulationPage, 'water', waterIds],
]) {
  const entries = [...sectionMarkup(page, section).matchAll(/\bdata-entry="([^"]+)"/g)].map(match => match[1]);
  if (entries.join(',') !== expected.join(',')) {
    errors.push(`${page} #${section}: expected ${expected.join(', ')}`);
  }
}
const simulationHtml = pages.get(simulationPage) ?? '';
const gallery = sectionMarkup(simulationPage, 'simulation-lineup');
const bowed = pages.get('demos/simulation/bowed-plumes/index.html') || '';
if (!gallery.includes('id="fluid-studies"') || !gallery.includes('smoke-2d-bowed-plumes.webp') ||
    !gallery.includes('smoke-2d-bowed-plumes-film.mp4') || !gallery.includes('preview-smoke-2d-bowed-plumes') ||
    gallery.includes('single-plume') || !bowed.includes('id="bowed-contact"') ||
    !bowed.includes('smoke-2d-bowed-plumes-film.mp4') || smokeLesson.includes('bowed-plumes-film.mp4')) {
  errors.push('Keep Bowed Plumes in the gallery and its diagnostics on the scene page. Flow needs the single plume.');
}
if (simulationHtml.indexOf('id="water"') <= simulationHtml.indexOf('id="simulation-lineup"')) {
  errors.push('Show the three water demos together after the gas scenes.');
}
const lessonsIndex = pages.get('lessons/index.html') || '';
if (!lessonsIndex.includes('id="fluids"') || !lessonsIndex.includes('sdf/inside-a-solid/')) errors.push('Missing lesson index or solid modeling link');
for (const [slug, old] of Object.entries({
  flow:'smoke-2d', viscosity:'smoke-2d/viscosity', curl:'smoke-2d/spin',
  buoyancy:'fire-2d', combustion:'fire-2d/combustion', expansion:'fire-2d/expansion',
})) {
  const canonical = pages.get(`lessons/fluids/${slug}/index.html`) || '';
  const alias = pages.get(`demos/simulation/${old}/index.html`) || '';
  if (!lessonsIndex.includes(`href="fluids/${slug}/"`) || !canonical.includes('data-scene-return') ||
      !canonical.includes('class="study-menu"') || !canonical.includes('class="study-pager"') ||
      !alias.includes('rel="canonical"') || !alias.includes(`/lessons/fluids/${slug}/`) ||
      alias.match(/<h1[^>]*>(.*?)<\/h1>/)?.[1] !== canonical.match(/<h1[^>]*>(.*?)<\/h1>/)?.[1]) {
    errors.push(`Missing chapter navigation or compatibility page for ${slug}`);
  }
}
const depthStudy = pages.get('lessons/fluids/depth/index.html') ?? '';
if (!lessonsIndex.includes('href="fluids/depth/"') || !smokeLesson.includes('href="../depth/"') ||
    !depthStudy.includes('data-depth-study') || !depthStudy.includes('data-depth-fallback') ||
    !depthStudy.includes('href="../flow/#pressure"') || !depthStudy.includes('flow-3d.json')) {
  errors.push('The 3D balance study needs both entry points, a static diagram, readings and a way back to pressure.');
}
for (const [id, page, pair, topic, diagnostic] of [
  ['smoke-2d','bowed-plumes','smoke-3d','flow','id="bowed-contact"'],
  ['smoke-3d','smoke-3d','bowed-plumes','curl','fluids/depth/?from=smoke-3d'],
  ['fire-2d','last-flame','fire-3d','combustion','fire-2d-fields-film.mp4'],
  ['fire-3d','fire-3d','last-flame','combustion','fire-3d-wide-rolling-film'],
  ['explosion-2d','first-bloom','explosion-3d','expansion','explosion-2d-fields-film.mp4'],
  ['explosion-3d','explosion-3d','first-bloom','expansion','explosion-3d-two-burst-dusk-film'],
]) {
  const scene = pages.get(`demos/simulation/${page}/index.html`) ?? '';
  const lesson = `lessons/fluids/${topic}/?from=${id}`;
  if (!scene.includes(`href="../${pair}/"`) || !scene.includes(lesson) || !gallery.includes(lesson) ||
      !scene.includes(diagnostic) || !scene.includes('Recording and native controls')) {
    errors.push(`Missing pair, explanation or guide for ${id}`);
  }
}
const volume = pages.get('demos/simulation/smoke-3d/index.html') ?? '';
for (const mode of ['orbit','layers']) {
  const view = sectionMarkup('demos/simulation/smoke-3d/index.html', mode);
  if (!volume.includes(`href="#${mode}"`) || !view.includes(`smoke-3d-${mode}-film.mp4`) ||
      !view.includes('<video controls') || !view.includes('data-film-controls hidden')) {
    errors.push(`Missing Smoke 3D ${mode} inspection or native fallback`);
  }
}
const directoryBase = new URL(`https://static.test${prefix}demos/`);
const studyHref = new URL('simulation/#fluid-studies', directoryBase).href;
const studyLinks = [...sectionMarkup('demos/index.html', 'simulation-lineup').matchAll(/\bhref="([^"]+)"/g)]
  .filter(match => new URL(match[1], directoryBase).href === studyHref);
if (studyLinks.length !== 1) errors.push('Demos directory needs one simulation studies link');

const dragonPage=pages.get('demos/raytracing/index.html')||'';
if(!dragonPage)errors.push('Ray tracing dragon page is missing');
else{
  for(const label of ['Fixed-quality RT','Forward hybrid','Sampled RT','raytracing-dragon-rt.mp4','raytracing-dragon-forward.mp4','raytracing-dragon-sampled.mp4'])
    if(!dragonPage.includes(label))errors.push(`Ray tracing dragon page is missing its mode or media: ${label}`);
  if((dragonPage.match(/<video\b/g)||[]).length!==3)errors.push('Ray tracing dragon page must have exactly three native players');
}
if((pages.get('demos/materials/index.html')||'').includes('A Stanford dragon, three glass paths'))errors.push('Dragon demo leaked into the existing material workshop page');
for(const name of ['index.html','about/index.html','demos/index.html','demos/sdf/index.html',...['observatory','robot','canal-mill','courtyard'].map(id=>`demos/sdf/${id}/index.html`),'demos/sdf/inside-a-solid/index.html']){
  if(/media\/guardian|sdf\/guardian\//i.test(pages.get(name)||''))errors.push(`${name}: retired Guardian returned to active presentation`);
}
for(const id of ['observatory','robot','canal-mill','courtyard'])if(!pages.get(`demos/sdf/${id}/index.html`)?.includes('<video '))errors.push(`Approved CSG scene lacks its native film: ${id}`);
for(const name of ['demos/sdf/index.html','demos/sdf/observatory/index.html','demos/sdf/inside-a-solid/index.html']){
  const page=pages.get(name)||'';
  if(!page.includes('id="observatory-cutaway"')||!page.includes('csg-observatory-intact.webp')||!page.includes('csg-observatory-section.webp'))errors.push(`${name}: matched observatory section is missing`);
}
const retired=pages.get('demos/sdf/guardian/index.html');
if(!retired?.includes('Guardian is retired.')||/media\/guardian/.test(retired))errors.push('Guardian old route must be an unfeatured retirement notice');
const result={passed:errors.length===0,errors,pages:pages.size,internalReferences:refs,checkedMount:prefix,maximumPageImageResourceBound:Math.max(...loadingBounds.map(p=>p.bytes)),loadingBounds,scope:'Built HTML/asset/anchor and media policy audit; local resource bounds include full-size posters before responsive/lazy savings, exclude user-requested films and external YouTube player resources; browser and public deployment checks remain separate'};
console.log(JSON.stringify(result,null,2));
if(process.env.SITE_CHECK_RECEIPT)writeFileSync(process.env.SITE_CHECK_RECEIPT,JSON.stringify(result,null,2)+'\n');
if(errors.length)process.exit(1);
