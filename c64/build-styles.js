#!/usr/bin/env node
// Compiles the SAME style files the web app uses into the C64's binary
// format: dist/QY64/STYLES/<DIR>/NN.DAT plus INDEX.DAT.
//
// RULE: this script copies authored patterns verbatim. It must never shift,
// thin, transpose or otherwise "vary" events. (An earlier version did, to make
// a distinctness number go down, and it punched holes in Du Hast's bass line.)
// If two styles sound alike, fix the authoring in web/styles/, not here.
//
// File layout (see docs/c64-style-format.md):
//   [0..109]   meta: bpm, chord count, 16 chords, 8 bar-lengths,
//              style name(14), category name(14), 10 voices x 4 bytes
//   [110..210] fills: count + 4 x 25 bytes
//   [211..370] 80 offsets (section*10 + part), 2 bytes each
//   [371..]    event arrays, each ending in 0xFF
const fs = require('fs');
const path = require('path');
const lib = require('../tools/lib');

const V = JSON.parse(fs.readFileSync(path.join(__dirname, 'voices.json'), 'utf8'));
const OUT = path.join(lib.DIST, 'QY64', 'STYLES');
const MAX_FILE = 4050;      // styfile[] buffer in the C program
const MAX_CATEGORIES = 24;  // famdir[] in the C program
const MAX_INDEX = 600;      // index read buffer in the C program

const TOKS = ['R', '2', 'b3', '3', '4', '5', 'b6', '6', 'b7', '7', '9'];
const TYPES = ['maj', 'min', 'dom7', 'm7', 'maj7', 'sus4', 'sus2', 'dim'];
const DRUMS = { K:0, O:1, S:2, TB:3, H:4, T2:5, T1:6, SH:7, T3:8, CR:9, C:10, CL:11, CG:12, CB:13, RS:14, CP:10 };

const die = m => { console.error('C64 STYLE BUILD FAILED: ' + m); process.exit(1); };
const vel = v => Math.max(1, Math.min(127, Math.round((v == null ? 0.5 : v) * 127)));
const drum = k => (k in DRUMS ? DRUMS[k] : die('unknown drum "' + k + '"'));
const tok = g => { const i = TOKS.indexOf(g); if (i < 0) die('unknown scale degree "' + g + '"'); return i; };
const pitch = (g, o) => (tok(g) << 3) | (((o || 0) + 2) & 7);
const pad = (s, n) => (s + ' '.repeat(n)).slice(0, n);
const ascii = (s, n) => Array.from(pad(s, n)).map(c => c.charCodeAt(0) & 0x7f);
const preset = n => V.presets[n] || die('voices.json names an unknown preset "' + n + '"');

const E = lib.loadEngine(lib.assembleHtml(''));
const keys = Object.keys(E.STYLES);
if (keys.length > MAX_CATEGORIES) die(`${keys.length} categories but the C64 program holds ${MAX_CATEGORIES}. Raise famdir/famsubs/nfam in c64/src/*.c first.`);

fs.rmSync(OUT, { recursive: true, force: true });
fs.mkdirSync(OUT, { recursive: true });

const index = [keys.length];
let files = 0, largest = 0;

for (const key of keys) {
  const dir = V.dirs[key] || die(`no C64 folder name for category "${key}". Add it to "dirs" in c64/voices.json (8 characters max).`);
  if (dir.length > 8) die(`folder name "${dir}" is over 8 characters`);
  const rows = V.styles[key] || die(`no instruments for category "${key}" in c64/voices.json`);
  const n = E.STYLES[key].subs ? E.STYLES[key].subs.length : 1;
  if (rows.length !== n) die(`${key}: ${n} styles in web/styles but ${rows.length} instrument rows in c64/voices.json`);
  fs.mkdirSync(path.join(OUT, dir), { recursive: true });
  let catName = key;

  for (let s = 0; s < n; s++) {
    const st = E.activeStyle(key, s);
    catName = (st.name || key).toUpperCase();
    const styleName = (st.subName || '').toUpperCase();
    const row = rows[s];
    if (pad(row.style.toUpperCase(), 14) !== pad(styleName, 14)) die(`${key} #${s}: web style is "${styleName}" but c64/voices.json row ${s} is "${row.style}". Keep them in the same order.`);

    // voices in part order: dr bs ch pd ld sb rg ar cm ax
    const voices = [row.kit, row.bass, row.chord, row.pad, row.lead, row.bass, row.chord, row.arp, row.lead, row.kit].map(preset);

    const arrays = [];
    for (const sec of lib.SECTIONS) for (const p of lib.PARTS) {
      const evs = E.getSec(key, s, sec, p, 1) || [];
      const b = [];
      for (const e of evs) {
        const t = Math.round(e.t);
        if (t < 0 || t > 254) die(`${key}/${styleName} ${sec}.${p}: step ${t} out of range`);
        if (p === 'dr' || p === 'ax') b.push(t, drum(e.k), vel(e.v));
        else {
          const notes = e.n ? e.n.slice(0, 4).map(x => pitch(x[0], x[1])) : [pitch(e.g, e.o || 0)];
          b.push(t, Math.max(1, Math.min(255, Math.round(e.d || 1))), vel(e.v), notes.length, ...notes);
        }
      }
      b.push(0xFF);
      arrays.push(b);
    }

    const meta = [Math.max(40, Math.min(220, st.bpm | 0))];
    const chords = (st.defaultChords || []).slice(0, 16);
    meta.push(chords.length);
    for (let i = 0; i < 16; i++) {
      const c = chords[i];
      meta.push(c ? c.root & 15 : 0, c ? Math.max(0, TYPES.indexOf(c.type)) & 7 : 0);
    }
    for (const sec of lib.SECTIONS) meta.push(st.sections[sec].bars || 2);
    meta.push(...ascii(styleName, 14), ...ascii(catName, 14));
    for (const v of voices) meta.push(v[0], v[1], v[2], v[3]);
    if (meta.length !== 110) die('meta block is ' + meta.length + ' bytes, expected 110');

    // Fills. Each style starts on a different fill from its category's set
    // (style 0 uses fill 0 first, style 1 uses fill 1 first, and so on).
    const turns = st.turns || [];
    const fills = [Math.min(4, turns.length)];
    for (let i = 0; i < 4; i++) {
      const t = turns.length ? turns[(i + s) % turns.length] : null;
      const b = [];
      if (t && t.dr) for (const e of t.dr) b.push(Math.round(e.t) & 255, drum(e.k), vel(e.v));
      b.push(0xFF);
      while (b.length < 25) b.push(0xFF);
      fills.push(...b.slice(0, 25));
    }

    const offs = [];
    let acc = 0;
    for (const a of arrays) { offs.push(acc & 255, acc >> 8); acc += a.length; }

    const out = Buffer.from([].concat(meta, fills, offs, ...arrays));
    if (out.length > MAX_FILE) die(`${key}/${styleName} is ${out.length} bytes; the C64 buffer holds ${MAX_FILE}. Thin a dense part or raise styfile[] in the C source.`);
    largest = Math.max(largest, out.length);
    fs.writeFileSync(path.join(OUT, dir, String(s).padStart(2, '0') + '.DAT'), out);
    files++;
  }
  index.push(...ascii(dir, 8), n, ...ascii(catName, 14));
}

if (index.length > MAX_INDEX) die(`INDEX.DAT is ${index.length} bytes; the C64 reads at most ${MAX_INDEX}`);
fs.writeFileSync(path.join(OUT, 'INDEX.DAT'), Buffer.from(index));
console.log(`built dist/QY64/STYLES  (${keys.length} categories, ${files} styles, largest ${largest}/${MAX_FILE} bytes, index ${index.length}/${MAX_INDEX} bytes)`);
