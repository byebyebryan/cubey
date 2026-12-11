import {readFileSync,readdirSync,existsSync,writeFileSync} from 'node:fs';
import {resolve,dirname,extname} from 'node:path';
import {fileURLToPath} from 'node:url';
const site=resolve(dirname(fileURLToPath(import.meta.url)),'..');
const dist=resolve(site,'dist');
const files=readdirSync(dist,{recursive:true}).filter(p=>p.endsWith('.html'));
const errors=[];let refs=0;const loadingBounds=[];
const pages=new Map(files.map(p=>[p,readFileSync(resolve(dist,p),'utf8')]));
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
  const bound=Buffer.byteLength(html)+[...initialAssets].reduce((sum,p)=>sum+readFileSync(resolve(dist,p)).length,0);
  loadingBounds.push({page:name,bytes:bound});
  if(bound>600_000)errors.push(`${name}: HTML/styles/scripts/all maximum-size poster images exceed 600 KB budget`);
}
for(const name of ['index.html','demos/index.html','demos/simulation/index.html','demos/sdf/index.html'])if(!pages.get(name)?.includes('<video '))errors.push(`${name}: overview has no playable film`);

function sectionMarkup(page, id) {
  return pages.get(page)?.match(new RegExp(`<section\\b[^>]*\\bid="${id}"[^>]*>([\\s\\S]*?)<\\/section>`))?.[1] ?? '';
}

const primarySimulation = ['water-3d', 'fire-3d', 'explosion-3d', 'shallow-water'];
const pairedSimulation = ['fire-3d', 'explosion-3d', 'water-3d', 'shallow-water'];
const studyIds = ['water-2d', 'smoke-2d'];
const smokeLesson = pages.get('demos/simulation/smoke-2d/index.html') ?? '';
const lessonOrder = [
  'id="advection-step-title"', 'data-advection-timeline="tracer"', 'data-advection-timeline="transport"',
  'data-advection-lookup', 'id="plume-flow-title"', 'id="time-step-title"', 'id="pressure-step-title"', 'data-pressure-station',
  'id="pressure-jacobi-title"', 'id="plume-application-title"', 'id="navier-stokes"', 'id="showcase"',
].map(marker => smokeLesson.indexOf(marker));
if (lessonOrder.some((position, i) => position < 0 || (i > 0 && position <= lessonOrder[i - 1]))) {
  errors.push('Smoke 2D must present each native recording after its mechanism, followed by the equations and showcase.');
}
const spinLesson = pages.get('demos/simulation/smoke-2d/spin/index.html') ?? '';
const gridPosition = spinLesson.indexOf('id="confinement-grid"');
if (gridPosition < 0 || gridPosition <= spinLesson.indexOf('id="curl"') || gridPosition >= spinLesson.indexOf('id="confinement"')) {
  errors.push('Show the confinement grid between the native curl and confinement comparisons.');
}
if (!smokeLesson.includes('href="spin/"') || !smokeLesson.includes('href="spin/#viscosity"')) {
  errors.push('Smoke 2D needs links to the spin study and the viscosity comparison.');
}
for (const id of ['curl', 'confinement']) {
  const section = sectionMarkup('demos/simulation/smoke-2d/spin/index.html', id);
  if (!section.includes('smoke-2d-single-plume-' + id + '.mp4') || !section.includes('<video controls')) {
    errors.push(`The spin lesson needs its native ${id} comparison.`);
  }
}
if (!spinLesson.includes('id="viscosity"')) errors.push('The spin lesson is missing its viscosity comparison.');
const simulationPage = 'demos/simulation/index.html';
for (const [page, section, expected] of [
  ['index.html', 'simulation-lineup', pairedSimulation],
  ['demos/index.html', 'simulation-lineup', primarySimulation],
  [simulationPage, 'simulation-lineup', pairedSimulation],
  [simulationPage, 'fluid-studies', studyIds],
]) {
  const entries = [...sectionMarkup(page, section).matchAll(/\bdata-entry="([^"]+)"/g)].map(match => match[1]);
  if (entries.join(',') !== expected.join(',')) {
    errors.push(`${page} #${section}: expected ${expected.join(', ')}`);
  }
}
const simulationHtml = pages.get(simulationPage) ?? '';
if (simulationHtml.indexOf('id="fluid-studies"') <= simulationHtml.indexOf('id="simulation-lineup"')) {
  errors.push(`${simulationPage}: 2D studies must follow the primary lineup`);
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
