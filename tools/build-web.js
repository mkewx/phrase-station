#!/usr/bin/env node
// Builds dist/phrase-station.html from web/engine.html + web/styles/*.js.
const fs = require('fs');
const path = require('path');
const vm = require('vm');
const lib = require('./lib');

// First pass without counts so we can load the engine and count styles.
let html = lib.assembleHtml('');
try {
  new vm.Script(lib.mainScript(html), { filename: 'phrase-station.js' });
} catch (e) {
  console.error('SYNTAX ERROR in the assembled app:\n  ' + e.message);
  if (e.stack) console.error(e.stack.split('\n').slice(0, 4).join('\n'));
  console.error('\nA category file in web/styles/ is almost certainly the cause. Check each one with:\n  node tools/check.js --files');
  process.exit(1);
}
const engine = lib.loadEngine(html);
const c = lib.countStyles(engine);
html = lib.assembleHtml(`${c.categories} categories &middot; ${c.styles} styles`);

fs.mkdirSync(lib.DIST, { recursive: true });
const out = path.join(lib.DIST, 'phrase-station.html');
fs.writeFileSync(out, html);
console.log(`built ${path.relative(lib.ROOT, out)}  (${(html.length / 1024).toFixed(0)} KB, ${c.categories} categories, ${c.styles} styles)`);
