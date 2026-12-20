# Phrase Station + The Jason Lee QY64

Two products built from one set of style files:

- **Phrase Station** (`dist/phrase-station.html`): a browser MIDI phrase arranger in the spirit of Yamaha's QY sequencers. **This is the current focus.**
- **The Jason Lee QY64** (`dist/QY64/`): the Commodore 64 Ultimate companion. Kept building and working, but in maintenance mode for now.

The owner is Jason. He is a songwriter, not a programmer. He judges this project by ear.

## Commands

```
npm run build        # web app + checks        -> dist/phrase-station.html
npm run check        # checks only
npm run table        # checks + density table for every style
npm run c64          # web build + C64 style data + C64 programs -> dist/QY64/
npm run all          # everything
node tools/check.js --files   # syntax-check each category file on its own
```

`npm run c64` needs cc65 **2.19** (`cl65` on PATH; a source build of the 2.19 tag prints "V2.18 - Git 5552824", which is correct). No other dependencies; no `npm install` needed.

## Layout

```
web/engine.html        the app shell: HTML, CSS, theory engine, arrangers, audio, UI
web/styles/NN-key.js   ONE FILE PER CATEGORY. This is where the music lives.
tools/                 build-web.js, check.js, lib.js
c64/build-styles.js    compiles web/styles into the C64 binary format
c64/voices.json        SID instrument per style, by preset name
c64/src/               C sources for the C64 program
docs/                  STATUS.md (worklist), plot-tracks.md, style-authoring.md, c64.md
dist/                  build output (not in git)
```

## Vocabulary (Jason's terms, use them)

- **Category**: a genre bucket (Machine, SAW, Italo Disco). In code: a key of `STYLES`, a "family".
- **Style**: one arrangement inside a category, written to one **plot track** (Du Hast, Together Forever). In code: an entry in `subs`, a "sub-style".
- **Plot track**: the real song a style is modeled on.

On the C64 the Y key is labeled CAT and the U key STYLE. The web UI still says STYLE / SUB-STYLE in two places (see docs/STATUS.md).

## The rules that matter most

These all come from real mistakes. Read docs/style-authoring.md before touching `web/styles/`.

1. **Styles are authored by hand to their plot track. Never by script.** Do not write code that shifts, thins, transposes, rotates or otherwise "varies" patterns or instruments to make styles differ. A past transform did this to push a distinctness number down and deleted a third of Du Hast's bass line. If two styles sound alike, write different music.
2. **Each style must stand on its own**: its own chords, tempo, drums, bass, chords and lead in both A and B, drawn from its plot track. The category is only the general idea.
3. **If you do not know how a song actually goes, stop and ask Jason.** Do not invent a character and present it as informed. He has said this more than once. Mark guesses in a comment in the style file and in docs/plot-tracks.md.
4. **Two categories per session at most.** Author, build, run the checks, tell Jason exactly what to listen for, then stop. He listens on the web version first, then the C64.
5. **Report what you verified and what you did not.** You cannot hear the output. Passing checks means the data is well formed, not that it sounds right. Say so.
6. **Style 0 is the anchor.** `subs[0]` must be just `{name:"..."}`. Its music lives at category level (`sections:`). Anything put in `subs[0].sections` is silently ignored by the engine.
7. **A style inherits any part it does not define from the anchor.** If style 3 has no `ld` in section B, it plays the anchor's lead. This is the main cause of "they all sound the same". Define `dr`, `bs`, `ch`, `ld` in both `A` and `B` for every style, or leave a part out on purpose and say so in a comment.
8. **Never run a global find-and-replace over `web/engine.html`.** It contains base64 audio. A version-label replace once corrupted two voice samples. Edit specific lines.
9. **Never renumber or reorder `web/styles/NN-*.js`.** The order is the category order in the app and on the C64. Add new categories at the end.
10. **Do not edit files in `dist/`.** They are regenerated.

## Adding a category (checklist)

1. `web/styles/NN-key.js` with the next number.
2. In `web/engine.html`, add `PATCHES.key` and `ARRP.key` next to the others (search for `PATCHES.freestyle`). Without them the browser fails on Start with `undefined is not an object (evaluating 'p.kick')`. `npm run check` catches this.
3. In `c64/voices.json`: a folder name under `dirs` (8 characters max) and one instrument row per style under `styles`, in the same order as the web file.
4. The C64 program holds 24 categories and reads a 600 byte index. Currently 21 and 484. `c64/build-styles.js` fails loudly at the limits.
5. Style names over 14 characters are cut off on the C64.
6. Add the plot tracks to docs/plot-tracks.md and update docs/STATUS.md.

## C64 rules (see docs/c64.md for the rest)

- The full program must end below `$A000`. It currently ends at `$9F97`, about 100 bytes spare. `c64/build.sh` checks this. Any feature added to `phrase64_full.c` has to pay for its bytes.
- **MIDI export capacity (`EVMAX`, now 420) is never traded away** for features. Export is the point of the program.
- `patbuf` must have its own memory. It was once aliased onto `styfile` and corrupted the loaded style.
- `c64/build-styles.js` copies patterns verbatim. Keep it that way.
- Jason copies `dist/QY64/` to `/USB2/QY64/` on the C64 Ultimate's USB drive, both `.PRG` files and the whole `STYLES` folder.

## Working with Jason

- Plain English. He often dictates by voice, so read for intent.
- Honest pushback and honest status. No forced positivity, no scolding. Real silver linings only.
- Partner tone: "let's figure this out".
- When a number in a report could mislead him (a "0 collisions" that only measured timing), say what it does and does not measure.
- He wants to be asked questions. Ask early rather than guess.
