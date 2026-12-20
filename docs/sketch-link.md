# Sketch links

Phrase Station can open a sketch from its web address. The iPhone widget uses this: you set up a category, style, tempo and chords on the Home Screen, tap "Open in Phrase Station", and the page opens with that sketch loaded, ready to play.

## Format

Everything goes after `#sketch=1`, separated by semicolons:

```
https://mkewx.github.io/phrase-station/#sketch=1;cat=saw;style=2;bpm=128;sec=A;chords=9-min,9-min,5-maj,5-maj,0-maj,0-maj,7-dom7,7-dom7
```

| Part | Meaning | Allowed |
|---|---|---|
| `sketch=1` | Marks the link as a sketch. Version 1. | Required, must come first |
| `cat` | Category, by its `STYLES` key | `pop`, `ind`, `saw`, ... (the part after the number in `web/styles/NN-key.js`) |
| `style` | Style inside the category, counted from 0 | 0 up to the number of styles minus 1 |
| `bpm` | Tempo | 40 to 240 |
| `sec` | Section to start on | `intro`, `A`, `B`, `fillA`, `fillB`, `end` |
| `chords` | Up to 32 bars, comma separated, each `root-type` | root 0 to 11 (0 = C, 9 = A, 10 = Bb); type `maj`, `min`, `dom7`, `m7`, `maj7`, `sus4`, `sus2`, `dim` |

## Rules

- Every part except `sketch=1` is optional. A part that is missing or wrong is ignored; the rest still loads.
- No `chords`: the style's own default progression loads. No `bpm`: the style's own tempo.
- `style` without `cat` means a style of the category already on screen.
- It never starts playing on its own. iPhones don't allow sound without a tap anyway.
- It works on a fresh load and when the page is already open (the `hashchange` event).
- Loading a sketch is undoable: the UNDO button brings back the chords you had before.
- After loading, the `#sketch...` part is removed from the address bar, so a reload doesn't load it again.

The code is `parseSketch` and `applySketch` in `web/engine.html`, just above the Boot section.

## Changing the format

The widget builds these links, so a change here can break it. Add new parts rather than changing old ones. If a part ever has to mean something else, use `sketch=2` and keep reading version 1.

## The widget

The iPhone widget's code is in `widget/` (`widget.js`, `widget.json`). Its list of categories, styles, tempos and starting chords (`CATS` at the top of `widget.js`) is a copy taken from `web/styles/` on 20 December 2026. When a category is re-authored, the widget keeps the old starting chords and tempo until that list is updated and the widget is rebuilt in a claude.ai chat with the iphone-widget-builder skill. The sketch link still works either way: Phrase Station plays whatever chords the link carries, with the style's current drums, bass and parts.
