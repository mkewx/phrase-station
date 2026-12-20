# Status and worklist

Last updated 14 November 2026, build v24. 21 categories, 112 styles.

20 December 2026: moved to GitHub (mkewx/phrase-station). Live at https://mkewx.github.io/phrase-station/, republished on every push to `main`. Phrase Station now opens sketch links from the iPhone widget (docs/sketch-link.md). Tested in headless Chrome; not yet tested from the widget on Jason's phone.

## Where each category stands

**A. Re-authored by hand to plot tracks, C64 instruments hand-picked**

| Category | File | Jason's verdict |
|---|---|---|
| Y2K Pop | 01-pop.js | Heard on web: "okay, certainly better". Not yet judged on the C64. |
| Machine | 02-ind.js | Same as above. Du Hast was "kinda close" before a bad transform broke it; the pulse is restored. |
| Italo Disco | 03-italo.js | Not yet heard. |
| Electro Folk | 04-folk.js | Not yet heard. THE SWAGGA is a guess (see plot-tracks.md). |
| SAW | 05-saw.js | Not yet heard. New in v24. |
| Quiet Storm | 06-rnb.js | Not yet heard. New in v24. |

None of these has Jason's final sign-off. Do not treat them as finished.

**B. Verses and choruses differ, but written before the current standard**

Early Synth, Urban Variety, Vintage Country, Psychedelic Pop, Freestyle (17 to 21). Each style has its own A and B. Not revisited against the plot tracks since.

**C. Not re-authored. Known to sound alike.**

Y2K Electro, Indie Rock, Piano Synthpop, Aggro House, Swedish Pop, New Age, Electro Disco, Britpop, New Romantic, Hair Metal (07 to 16).

In Electro Disco, Britpop, New Romantic and Hair Metal, **no style has its own B section**, so every chorus in the category is the anchor's. `npm run check` lists these.

C64 instruments in groups B and C are leftovers from an old mechanical rotation (no `"picked": true` in `c64/voices.json`). Re-pick them when each category is re-authored.

## Order of work Jason asked for

1. He tests v24 on the web, then the C64, and reports back on the six group A categories.
2. Continue re-authoring, two categories per session, plot tracks from Jason each time.
3. Web version improvements, his priorities (he has said "a lot about the web version can be improved" and has not listed specifics yet. Ask him.)

## Open design questions (Jason decides)

- **Generated parts are per category, not per style.** Rhythm guitar, arp, countermelody, sub-bass and aux percussion come from one arranger per category, so they are the same in every style. On the C64 only 6 of 10 parts sound at once and the busiest win, so a shared arp can dominate every style. Options: author them per style, make the arrangers take the style into account, or let a style switch a generated part off. Not started.
- **Sections C and D are derived from A and B**, never authored.
- **The web app has one audio patch per category**, not per style. The C64 has per-style instruments. Per-style patches on the web would help the "stands on its own" goal.
- **Web UI wording**: a section header still says STYLE where Jason now says category, and one status line says SUB-STYLE. The C64 was renamed (Y = CAT, U = STYLE). The web was left alone because it could not be checked in a browser here.
- **Names over 14 characters** are cut on the C64 (TOGETHER FOREVER, MOMENTS IN LOVE and about a dozen older ones).

## Banked ideas (not active)

- More C64 voices: the ARM2SID can do 3 SID + FM. Never confirmed that FM makes sound on Jason's machine. Park until the styles are right.
- C64 distribution as a cartridge or disk image. Notes in docs/easyflash-cartridge-notes.md and docs/c64.md. Parked: not ready to distribute.

## Not verified in this handoff

- The web app was **not run in a browser** after the split. Verified instead: the assembled script parses, the engine loads in Node, all checks pass, and the code outside the style data is identical to v23 except the version label and two repaired audio samples.
- Nothing was listened to. Every musical claim in the style comments is intent, not confirmation.
- The C64 programs are byte-identical to v23's, which Jason has run. The new style data has not been on real hardware.

## History worth knowing

- v20: a script "varied" timing, pitch and instruments to reduce measured sameness. It damaged the music. Removed in v21. Nothing like it exists now and nothing like it should come back.
- Earlier "zero collisions" reports compared event timing only. Styles with different timing but the same notes and instruments still sounded identical.
- v17 and v19: a blanket version-label replace changed three characters inside two embedded voice samples. Repaired in v24 from the last clean build.
- Sub-style 0 overrides being ignored, and parts falling through to the anchor, caused several rounds of fixes that appeared to work and did nothing.
