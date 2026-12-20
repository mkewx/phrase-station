// Shared helpers: assemble the web app from its parts, and load the style
// engine inside Node so tools can ask it exactly what the browser would play.
const fs = require('fs');
const path = require('path');

const ROOT = path.join(__dirname, '..');
const STYLES_DIR = path.join(ROOT, 'web', 'styles');
const TEMPLATE = path.join(ROOT, 'web', 'engine.html');
const DIST = path.join(ROOT, 'dist');
const PKG = JSON.parse(fs.readFileSync(path.join(ROOT, 'package.json'), 'utf8'));

const SECTIONS = ['intro', 'A', 'B', 'C', 'D', 'fillA', 'fillB', 'end'];
const PARTS = ['dr', 'bs', 'ch', 'pd', 'ld', 'sb', 'rg', 'ar', 'cm', 'ax'];

// Category files are joined in filename order. The numeric prefix IS the
// order the categories appear in the app (and on the C64), so never renumber
// an existing file; add new categories at the end.
function styleFiles() {
  return fs.readdirSync(STYLES_DIR).filter(f => /^\d+-\w+\.js$/.test(f)).sort();
}

function assembleStylesSource() {
  return styleFiles().map(f => fs.readFileSync(path.join(STYLES_DIR, f), 'utf8').replace(/\s+$/, '') + '\n').join('');
}

// Returns the complete HTML text of the app.
function assembleHtml(counts) {
  let html = fs.readFileSync(TEMPLATE, 'utf8');
  if (html.split('/*@@STYLES@@*/').length !== 2) throw new Error('engine.html must contain exactly one /*@@STYLES@@*/ marker');
  html = html.replace('/*@@STYLES@@*/', () => assembleStylesSource());
  const label = 'v' + PKG.version.split('.')[0];
  html = html.split('@@VERSION@@').join(label);
  html = html.split('@@COUNTS@@').join(counts || '');
  return html;
}

// The app's own <script> (the one that defines STYLES).
function mainScript(html) {
  const re = /<script>([\s\S]*?)<\/script>/g;
  let m;
  while ((m = re.exec(html))) if (m[1].includes('const STYLES = {')) return m[1];
  throw new Error('could not find the main script in the HTML');
}

// Runs everything above the Transport section (style data, theory engine,
// arrangers) with a stubbed Tone.js, and hands back the pieces tools need.
function loadEngine(html) {
  const script = mainScript(html);
  const marker = '/* ---------- Transport ----------';
  const cut = script.indexOf(marker);
  if (cut < 0) throw new Error('Transport marker missing from engine script');
  const stub = `
    const window = {};
    const Tone = { getContext(){ return { rawContext:{ currentTime:0 } }; },
      Transport:{ scheduleRepeat(){ return 1; }, bpm:{ value:120 }, stop(){}, clear(){}, start(){} },
      Time(){ return { toSeconds(){ return 0.125; } }; },
      Frequency(){ return { toFrequency(){ return 440; } }; },
      Draw:{ schedule(){} } };
  `;
  const tail = '\nreturn { STYLES, PATCHES, ARRP, activeStyle, getSec };';
  return new Function(stub + script.slice(0, cut) + tail)();
}

function countStyles(engine) {
  const keys = Object.keys(engine.STYLES);
  let styles = 0;
  for (const k of keys) styles += engine.STYLES[k].subs ? engine.STYLES[k].subs.length : 1;
  return { categories: keys.length, styles };
}

module.exports = { ROOT, DIST, PKG, SECTIONS, PARTS, styleFiles, assembleHtml, mainScript, loadEngine, countStyles };
