# Writing styles

Everything a style plays is in `web/styles/NN-key.js`. Both the web app and the C64 build read these files.

## Shape of a category file

```js
  key: {
    name:"CATEGORY NAME", tag:"one-line description", bpm:118, swing:0.5,
    defaultChords:[ {root:9,type:"min"}, ... 8 entries, one per bar ... ],
    turns:[ {dr:[...]}, ... up to 4 drum fills used at bar ends ... ],
    sections:{                      // THIS IS STYLE 0, THE ANCHOR
      intro:{ bars:2, dr:[...], bs:[...], pd:[...] },
      A:{ bars:2, dr:[...], bs:[...], ch:[...], pd:[...], ld:[...] },
      B:{ bars:2, ... },
      fillA:{ bars:1, next:"A", ... },
      fillB:{ bars:1, next:"B", ... },
      end:{ bars:1, stop:true, ... },
    },
    subs:[
      {name:"ANCHOR STYLE NAME"},   // style 0: name only
      {name:"SECOND STYLE", defaultChords:[...], bpm:129, swing:0.54,
       sections:{ A:{ bars:2, ... }, B:{ bars:2, ... } }},
      ...
    ],
  },
```

The file is a fragment (it starts with the key and ends with `},`). `tools/build-web.js` joins the fragments inside `const STYLES = { ... }`.

## Events

Time is in 16th-note steps. A 2-bar section runs from `t:0` to `t:31`.

| Part | Event | Fields |
|---|---|---|
| `dr`, `ax` (drums, aux percussion) | `{t:4,k:"S",v:0.9}` | `k` drum, `v` velocity 0 to 1 |
| `bs`, `ld`, `sb` (single notes) | `{t:0,g:"R",o:0,d:2,v:0.9}` | `g` scale degree, `o` octave offset, `d` length in steps |
| `ch`, `pd`, and any part with chords | `{t:0,d:4,v:0.6,n:[["R",0],["b3",0],["5",0]]}` | `n` list of `[degree, octave]`, 4 notes max on the C64 |

- Degrees: `R 2 b3 3 4 5 b6 6 b7 7 9`. They are relative to the chord playing at that moment, so one pattern follows any progression.
- Drums: `K` kick, `S` snare, `H` closed hat, `O` open hat, `C`/`CP` clap, `CR` crash, `T1 T2 T3` toms, `RS` rimshot, `CL` clave, `CG` conga, `CB` cowbell, `TB` tambourine, `SH` shaker.
- Chord roots are numbers 0 to 11 (0 = C). The app displays flats: Eb, Ab, Bb, never D#, G#, A#.
- Chord types: `maj min dom7 m7 maj7 sus4 sus2 dim`.

## Helpers (defined in web/engine.html)

- `rpt(events, bars)` repeat a one-bar pattern
- `hats8(bars, v)`, `hats16(bars, base, accent, skipSteps)` hi-hats
- `octBass(bars, vLo, vHi)` octave-jumping eighths; `octBass16(...)` sixteenths
- `chArp16(bars, [[degree, octave, velocity], ...])` running 16th arp

Helpers are convenient and they are also how styles end up identical. Three styles that all call `octBass16` have the same bass line. Use a helper when the plot track really has that figure, and write the notes out when it does not.

## What the engine fills in for you

- **Missing parts in a style come from the anchor** (style 0). See rule 7 in CLAUDE.md.
- **Sections C and D** are derived from A and B (`deriveC`, `deriveD` in engine.html). They are not authored today.
- **intro, fills and end** are derived from a style's own A and B when it does not write its own.
- **Five parts are generated per category, not per style**: rhythm guitar `rg`, arp `ar`, countermelody `cm`, sub-bass `sb`, aux percussion `ax` (`rgGen`, `arGen`, `cmGen`, `sbGen`, `axGen`). Every style in a category gets the same ones unless the style file writes its own. This is the largest remaining source of sameness and it is a design decision still open (docs/STATUS.md).
- A part can be `{alts:[patternA, patternB]}`. The engine picks one by a fixed hash of category, style and section.

## Method for one style

1. Name the plot track and what defines it: tempo, feel (straight, swung, four-on-floor, breakbeat, half-time), what the bass does, what the hook's rhythm is, how busy or sparse it is, what changes in the chorus.
2. If you cannot answer those from real knowledge of the song, ask Jason.
3. Write chords, tempo and swing. Then drums, bass, chords, pad, lead for A (verse feel) and B (chorus feel).
4. Put a comment above the style saying what you were going for. Jason and future sessions read these.
5. `npm run build`. Fix failures. Read the sameness warnings for your category and decide each one on musical grounds. Two ballads holding the same whole-bar pad is fine. Six styles sharing one bass line is not.
6. Pick C64 instruments by hand in `c64/voices.json` and set `"picked": true`.
7. Tell Jason the tempo and the one or two things to listen for in each style, and which ones you are least sure of.

## Checks

`tools/check.js` fails on: syntax errors, a missing section, a missing audio patch, tempo out of range, and the Du Hast golden test (its bass must be 16 unbroken eighth notes).

It warns on: names over 14 characters, and styles in one category with identical drums, bass or lead in A or B (parts of 4 events or fewer are ignored).

Add a golden test when Jason signs off on a signature part, so it cannot be damaged later.
