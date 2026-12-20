#!/usr/bin/env node
// Checks the style data. Hard failures exit non-zero. Warnings are things a
// human should listen to, not things a script should "fix".
//
//   node tools/check.js            full check
//   node tools/check.js --files    also syntax-check each category file alone
//   node tools/check.js --table    print the density table for every style
const fs = require('fs');
const path = require('path');
const vm = require('vm');
const lib = require('./lib');

const args = process.argv.slice(2);
let failures = 0, warnings = 0;
const fail = m => { failures++; console.log('  FAIL  ' + m); };
const warn = m => { warnings++; console.log('  warn  ' + m); };

if (args.includes('--files')) {
  console.log('Per-file syntax:');
  const helpers = 'const rpt=()=>[],hats16=()=>[],hats8=()=>[],sh16=()=>[],octBass=()=>[],octBass16=()=>[],chArp16=()=>[];';
  for (const f of lib.styleFiles()) {
    const src = fs.readFileSync(path.join(lib.ROOT, 'web', 'styles', f), 'utf8');
    try { new vm.Script(helpers + 'const x={' + src + '};', { filename: f }); console.log('  ok    ' + f); }
    catch (e) { fail(f + ': ' + e.message); }
  }
}

const html = lib.assembleHtml('');
try { new vm.Script(lib.mainScript(html)); } catch (e) { fail('assembled app does not parse: ' + e.message); process.exit(1); }
const E = lib.loadEngine(html);
const keys = Object.keys(E.STYLES);

console.log('Structure:');
let total = 0;
for (const k of keys) {
  const n = E.STYLES[k].subs ? E.STYLES[k].subs.length : 1;
  // Audio patch + percussion arranger must exist or the browser throws
  // "undefined is not an object (evaluating 'p.kick')" on Start.
  if (!E.PATCHES[k] || !E.PATCHES[k].kick) fail(`${k}: no audio patch (PATCHES.${k}) - the web app cannot play this category`);
  if (E.ARRP[k] === undefined) fail(`${k}: no aux-percussion setting (ARRP.${k})`);
  for (let i = 0; i < n; i++) {
    total++;
    const st = E.activeStyle(k, i);
    for (const sec of lib.SECTIONS) {
      if (!st.sections[sec] || !st.sections[sec].bars) fail(`${k}/${st.subName}: section ${sec} missing`);
    }
    if (!st.bpm || st.bpm < 40 || st.bpm > 220) fail(`${k}/${st.subName}: bpm ${st.bpm} out of range`);
    if (!(st.defaultChords || []).length) fail(`${k}/${st.subName}: no default chords`);
    if ((st.subName || '').length > 14) warn(`${k}/${st.subName}: name is over 14 characters and will be cut on the C64`);
  }
}
if (!failures) console.log(`  ok    ${keys.length} categories, ${total} styles, all 8 sections present, all have audio patches`);

// Golden tests: plot-track signatures that must never be damaged again.
console.log('Golden tests:');
(function duHast() {
  const n = E.STYLES.ind.subs.findIndex(s => s.name === 'DU HAST STOMP');
  if (n < 0) return fail('DU HAST STOMP not found in Machine');
  const t = E.getSec('ind', n, 'A', 'bs', 1).map(e => e.t).join(' ');
  const want = Array.from({ length: 16 }, (_, i) => i * 2).join(' ');
  if (t !== want) fail('DU HAST STOMP bass is not an unbroken eighth-note pulse: ' + t);
  else console.log('  ok    Du Hast bass pulse is unbroken (16 eighths)');
})();

// Sameness report. Compares the parts that carry a style's identity.
console.log('Sameness (styles in one category sharing identical drums, bass or lead):');
let same = 0;
for (const k of keys) {
  const n = E.STYLES[k].subs ? E.STYLES[k].subs.length : 1;
  for (const sec of ['A', 'B']) for (const p of ['dr', 'bs', 'ld']) {
    const seen = {};
    for (let i = 0; i < n; i++) {
      const ev = E.getSec(k, i, sec, p, 1) || [];
      if (ev.length <= 4) continue;            // a lone crash or two held notes are not a pattern
      const sig = JSON.stringify(ev.map(e => [e.t, e.k || e.g || (e.n || []).map(x => x[0]).join('+')]));
      (seen[sig] = seen[sig] || []).push(E.activeStyle(k, i).subName);
    }
    for (const s in seen) if (seen[s].length > 1) { same++; warn(`${E.STYLES[k].name} ${sec}.${p}: ${seen[s].join(' = ')}`); }
  }
}
if (!same) console.log('  ok    none');

if (args.includes('--table')) {
  console.log('\nSection A density (drums / bass / chords / lead):');
  for (const k of keys) {
    console.log(E.STYLES[k].name);
    const n = E.STYLES[k].subs ? E.STYLES[k].subs.length : 1;
    for (let i = 0; i < n; i++) {
      const st = E.activeStyle(k, i);
      const c = p => String((E.getSec(k, i, 'A', p, 1) || []).length).padStart(3);
      console.log(`  ${st.subName.padEnd(18)} ${String(st.bpm).padStart(3)}bpm  ${c('dr')} /${c('bs')} /${c('ch')} /${c('ld')}`);
    }
  }
}

console.log(`\n${failures} failure(s), ${warnings} warning(s)`);
process.exit(failures ? 1 : 0);
