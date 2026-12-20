# Phrase Station + The Jason Lee QY64

Everything needed to rebuild both versions from scratch.

**Play it:** https://mkewx.github.io/phrase-station/ (rebuilt automatically by `.github/workflows/pages.yml` on every push to `main`; GitHub Pages source must be set to "GitHub Actions").

## What you need on your computer

1. **Node.js** version 18 or newer (nodejs.org). This builds the web app and the C64 style files.
2. **Claude Code**.
3. Only if you want to rebuild the C64 programs: **cc65 version 2.19**. On a Mac, `brew install cc65` installs it. The build prints whether the program still fits in memory, which is the check that matters. (Some 2.19 builds report themselves as "V2.18 - Git"; that is the same compiler.) `dist/` is not stored in git, so the C64 programs only exist after `npm run c64`. The last hand-built copy is qy64-v24.zip from the claude.ai chat.

## First run

Open a terminal in this folder and type:

```
npm run build
```

That writes `dist/phrase-station.html`. Open it in a browser, or send it to your phone the way you have been.

For the C64:

```
npm run c64
```

Then copy everything in `dist/QY64/` to `/USB2/QY64/` on the USB drive (delete the old `STYLES` folder first).

## Starting a Claude Code session

Open Claude Code in this folder. It reads `CLAUDE.md` on its own. A good first message:

> Read CLAUDE.md and docs/STATUS.md, run npm run build, and tell me where things stand.

Then give it two categories and their plot tracks, the same way as before.

## Where things are

- `web/styles/` one file per category. The music.
- `web/engine.html` the app itself.
- `c64/` the Commodore 64 program and its style compiler.
- `docs/STATUS.md` what is done, what is not, and what has not been verified.
- `docs/plot-tracks.md` the song behind every style.

## Saving your work

This folder is a git repository. After a session you are happy with, ask Claude Code to "commit this". If a later change makes something worse, ask it to "show me what changed in the Machine category" or "put Du Hast back the way it was in the last commit".
