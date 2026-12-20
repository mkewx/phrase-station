// Phrase Station sketch pad. Pick a category and style, set tempo, section and 8 bars of chords,
// then open the sketch in Phrase Station (web) to hear it. Link format: docs/sketch-link.md in mkewx/phrase-station.
const SITE = "https://mkewx.github.io/phrase-station/";
// [key, name, ["Style|bpm|root.type x8"]]. type index into TYPES. Generated from web/styles in the repo, v24.
const CATS = [
  ["pop", "Y2K Pop", ["Tearin Up|100|0.1 0.1 8.0 8.0 3.0 3.0 10.0 10.0","Baby One More|93|0.1 0.1 7.0 7.0 8.0 8.0 3.0 3.0","Gimme More|113|0.1 0.1 0.1 0.1 8.0 8.0 8.0 8.0","Three|130|1.1 1.1 9.0 9.0 4.0 4.0 6.0 6.0","Lights Go Out|100|5.0 5.0 2.1 2.1 10.0 10.0 0.0 0.0","That Way|85|9.1 9.1 5.0 5.0 0.0 0.0 7.0 7.0"]],
  ["ind", "Machine", ["Closer Groove|105|8.1 8.1 8.1 8.1 3.0 3.0 1.0 1.0","Firestarter|140|4.1 4.1 4.1 4.1 0.0 0.0 2.0 2.0","Du Hast Stomp|122|11.1 11.1 11.1 11.1 7.0 7.0 9.0 9.0","Breathe|136|2.1 2.1 2.1 2.1 10.0 10.0 0.0 0.0","Pig March|150|7.1 7.1 7.1 7.1 3.0 3.0 5.0 5.0","Stitches|118|6.1 6.1 4.0 4.0 1.0 1.0 11.0 11.0"]],
  ["italo", "Italo Disco", ["Tarzan Boy|118|11.1 11.1 9.0 9.0 7.0 7.0 4.1 4.1","Bolero Drama|116|9.1 9.1 5.0 5.0 7.0 7.0 9.1 9.1","Vamos Playa|134|9.0 9.0 5.0 5.0 2.0 2.0 9.0 9.0","Dolce Vita|120|2.1 2.1 10.0 10.0 0.0 0.0 5.0 5.0","Lady Of Ice|108|9.1 9.1 9.1 9.1 5.0 5.0 7.0 7.0"]],
  ["folk", "Electro Folk", ["Uneventful|96|0.0 9.1 5.0 7.0 0.0 9.1 5.0 5.0","Pay No Mind|94|7.0 7.0 0.0 0.0 9.1 9.1 5.0 5.0","Hell Yes|106|4.1 4.1 4.1 4.1 11.0 11.0 1.0 1.0","The Swagga|90|9.1 9.1 5.0 5.0 7.0 7.0 9.1 9.1","Take Manhattan|112|9.1 9.1 9.1 9.1 0.0 0.0 7.0 7.0"]],
  ["saw", "SAW", ["Together Forever|118|9.1 9.1 5.0 5.0 0.0 0.0 7.0 7.0","Spin Me Round|129|4.1 4.1 4.1 4.1 0.0 0.0 11.0 11.0","Whatever I Do|136|2.1 2.1 10.0 10.0 5.0 5.0 0.0 0.0","Number One|112|5.0 5.0 2.1 2.1 10.0 10.0 0.0 0.0","Venus Stomp|124|7.1 7.1 5.0 5.0 0.0 0.0 7.1 7.1","So Lucky|120|0.0 0.0 9.1 9.1 5.0 5.0 7.0 7.0"]],
  ["rnb", "Quiet Storm", ["Sexual Healing|94|2.1 2.1 7.0 7.0 0.0 0.0 9.1 9.1","Nite And Day|104|4.1 4.1 9.1 9.1 2.0 2.0 11.0 11.0","Whip Appeal|98|5.0 5.0 2.1 2.1 10.0 10.0 0.0 0.0","Dont Go Girl|76|0.0 0.0 9.1 9.1 5.0 5.0 7.0 7.0","Moments In Love|88|7.0 7.0 7.0 7.0 4.1 4.1 4.1 4.1","Tender Love|82|10.0 10.0 7.1 7.1 3.0 3.0 5.0 5.0"]],
  ["electro", "Y2K Electro", ["Maneater Stomp|105|9.1 9.1 5.0 4.2 9.1 9.1 5.0 4.2","Gimme Buzz|113|9.1 9.1 9.1 7.0 9.1 9.1 10.0 4.2","Apologize Keys|118|9.1 5.0 0.0 7.5 9.1 5.0 2.3 4.2","Tiktok Floor|120|9.1 5.0 7.0 4.3 9.1 5.0 7.5 4.2","ET Stomp|152|4.1 0.0 7.0 2.0 4.1 0.0 7.0 11.2"]],
  ["indie", "Indie Rock", ["Washing Machine|132|9.1 5.0 0.0 7.0 9.1 5.0 0.0 7.0","Goodbye Albert|116|7.0 11.2 4.1 2.0 0.0 7.0 9.1 2.2","Happy Dictator|112|4.3 9.3 4.3 9.3 0.4 11.2 4.3 7.0","Bittersweet|138|0.0 4.2 5.0 7.0 0.0 4.2 2.1 7.2","Wrong|100|9.1 9.1 5.1 9.1 9.1 9.1 5.1 4.2","Ride Lonesome|96|2.0 0.0 7.0 2.0 2.0 0.0 7.0 9.1"]],
  ["piano", "Piano Synthpop", ["Midnight Comp|96|9.3 2.3 7.2 0.4 9.3 2.3 7.2 0.4","Ballad Nocturne|72|0.4 9.3 2.3 7.2 4.3 9.2 2.3 7.5","Uptown Pop|118|9.3 5.4 0.4 7.5 9.3 5.4 2.3 7.2","Waltz In Four|84|0.4 4.3 2.3 7.2 0.4 4.3 5.4 7.5"]],
  ["house", "Aggro House", ["Freestyle Falling|118|9.1 7.0 5.0 7.0 9.1 7.0 5.0 7.0","Slippy Break|140|4.1 4.1 0.0 0.0 4.1 4.1 2.0 2.0","So Hard|122|9.1 5.0 9.1 5.0 9.1 7.0 10.0 4.2","Chorus Bleep|126|9.1 0.0 7.0 2.1 9.1 0.0 5.0 7.0","Silent Morning|116|2.1 10.0 0.0 9.2 2.1 10.0 5.0 9.2","Hip House Get Up|124|2.1 5.0 7.0 2.1 2.1 5.0 7.0 9.2"]],
  ["swedish", "Swedish Pop", ["Sign Engine|95|9.1 5.0 7.0 9.1 9.1 5.0 7.0 4.1","All She Wants|96|9.1 7.0 9.1 7.0 9.1 7.0 5.0 4.2","Danger Run|94|9.1 5.0 9.1 7.0 9.1 5.0 2.1 4.2","Happy Nation Chant|92|9.1 7.0 5.0 7.0 9.1 7.0 5.0 4.1"]],
  ["newage", "New Age", ["Orinoco Sail|85|0.0 10.0 0.0 10.0 5.0 7.0 0.0 0.0","Only Time Still|60|0.0 9.1 5.0 0.0 0.0 9.1 5.0 7.5","Sadeness Break|101|2.1 2.1 10.0 0.0 2.1 2.1 10.0 9.2","Innocence Chant|88|9.1 5.0 7.0 9.1 9.1 5.0 7.0 4.1"]],
  ["disco", "Electro Disco", ["Love Pulse|125|2.1 2.1 2.1 2.1 2.1 2.1 0.0 0.0","Eternity Drive|122|9.1 9.1 5.0 5.0 0.0 0.0 7.0 7.0","Wear It Out|116|5.0 5.0 10.0 10.0 7.3 7.3 0.2 0.2","Stay Alive Strut|104|5.1 5.1 3.0 3.0 10.0 10.0 5.1 5.1","More Strings|118|0.0 9.1 5.0 7.0 0.0 9.1 2.1 7.2","Munich Machine|128|9.1 9.1 9.1 9.1 5.0 5.0 7.0 7.0"]],
  ["brit", "Britpop", ["Park Bounce|126|9.0 9.0 2.0 2.0 4.0 4.0 9.0 9.0","Girls Boys Pulse|130|4.1 4.1 7.0 7.0 2.0 2.0 9.0 9.0","Tomorrow Anthem|112|0.0 7.0 9.1 5.0 0.0 7.0 5.0 5.0","Lazy Brass|124|7.0 2.0 4.1 0.0 7.0 2.0 0.0 0.0","This Low|86|9.1 9.1 5.0 5.0 0.0 0.0 7.0 7.0","Beetle Swing|96|4.2 4.2 9.2 9.2 0.0 0.0 7.0 7.0"]],
  ["romantic", "New Romantic", ["Reflex Funk|126|9.1 9.1 5.0 5.0 0.0 0.0 7.0 7.0","True Ballad|70|0.0 9.1 5.0 7.0 0.0 9.1 2.1 7.0","Long Story|134|2.1 2.1 10.0 10.0 5.0 5.0 0.0 0.0","New Moon|120|4.1 4.1 0.0 0.0 7.0 7.0 2.0 2.0","New Song Bop|132|5.0 5.0 0.0 0.0 9.1 9.1 7.0 7.0","Hungry Drive|127|5.1 5.1 3.0 3.0 10.0 10.0 0.0 0.0"]],
  ["hair", "Hair Metal", ["Photo Stomp|120|4.0 4.0 9.0 9.0 11.0 11.0 4.0 4.0","Rock Ages|96|2.0 2.0 9.0 9.0 7.0 7.0 2.0 2.0","What It Takes|104|0.0 0.0 5.0 5.0 9.1 9.1 7.0 7.0","Love Bites|76|9.1 9.1 5.0 5.0 0.0 0.0 7.0 7.0","Is This Love|82|7.0 7.0 2.0 2.0 4.1 4.1 0.0 0.0","Broken Wings|94|2.1 2.1 10.0 10.0 5.0 5.0 0.0 0.0"]],
  ["esynth", "Early Synth", ["The Model|120|0.1 0.1 8.0 8.0 3.0 3.0 7.0 7.0","Utopia Pulse|124|9.1 9.1 9.1 9.1 5.0 5.0 7.0 7.0","Eternity Machine|128|4.1 4.1 0.0 0.0 11.0 11.0 4.1 4.1","Photographic|132|2.1 2.1 10.0 10.0 5.0 5.0 0.0 0.0","Only You Warm|96|5.0 5.0 2.1 2.1 10.0 10.0 0.0 0.0"]],
  ["urban", "Urban Variety", ["Stay High Dark|76|2.1 2.1 2.1 2.1 10.0 10.0 0.0 0.0","Syrup Crawl|68|7.1 7.1 7.1 7.1 3.0 3.0 5.0 5.0","T-Shirt Trap|70|4.1 4.1 0.0 0.0 11.0 11.0 4.1 4.1","This DJ Glide|92|5.0 5.0 7.1 7.1 10.0 10.0 0.0 0.0","Dont Save Bounce|82|9.1 9.1 9.1 9.1 5.0 5.0 7.0 7.0"]],
  ["country", "Vintage Country", ["Suspicious Sway|112|7.0 7.0 0.0 0.0 2.0 2.0 7.0 7.0","Hot Dog Shuffle|150|9.0 9.0 2.0 2.0 4.0 4.0 9.0 9.0","Chattahoochee|130|2.0 2.0 7.0 7.0 9.0 9.0 2.0 2.0","Carrying Love|98|0.0 0.0 5.0 5.0 7.0 7.0 0.0 0.0","Texas Women|138|4.0 4.0 9.0 9.0 11.0 11.0 4.0 4.0"]],
  ["psych", "Psychedelic Pop", ["Light My Fire|126|9.1 9.1 6.1 6.1 9.1 9.1 6.1 6.1","White Rabbit|84|6.0 6.0 7.0 7.0 9.0 9.0 6.0 6.0","Across Universe|82|2.0 2.0 11.1 11.1 6.1 6.1 7.0 7.0","God Only Knows|120|4.0 4.0 11.1 11.1 9.0 9.0 6.1 6.1","The End Drone|72|2.1 2.1 2.1 2.1 2.1 2.1 0.0 0.0"]],
  ["freestyle", "Freestyle", ["Diamond Girl|118|9.1 9.1 5.0 5.0 0.0 0.0 7.0 7.0","Spring Love|112|2.1 2.1 10.0 10.0 5.0 5.0 0.0 0.0","Party Your Body|120|7.1 7.1 3.0 3.0 10.0 10.0 5.0 5.0","It Takes Two|98|4.1 4.1 4.1 4.1 0.0 0.0 11.0 11.0","Beginning End|106|0.1 0.1 8.0 8.0 3.0 3.0 7.0 7.0"]],
];
const ROOTS = ["C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"];
const TYPES = ["maj", "min", "dom7", "m7", "maj7", "sus4", "sus2", "dim"];
const TAGS = ["", "m", "7", "m7", "maj7", "sus4", "sus2", "dim"];
const WORDS = ["Major", "Minor", "7th", "Minor 7", "Major 7", "Sus 4", "Sus 2", "Dim"];
const styleOf = (k, s) => { const [name, bpm, ch] = CATS[k][2][s].split("|"); return { name, bpm: +bpm, ch: ch.split(" ").map(p => p.split(".").map(Number)) }; };
const fresh = (s, keepSel) => { const st = styleOf(s.k, s.s); s.bpm = st.bpm; s.ch = st.ch; if (!keepSel) s.sel = 0; };
const chordName = c => ROOTS[c[0]] + TAGS[c[1]];
const linkOf = s => SITE + "#sketch=1;cat=" + CATS[s.k][0] + ";style=" + s.s + ";bpm=" + s.bpm + ";sec=" + s.sec + ";chords=" + s.ch.map(c => c[0] + "-" + TYPES[c[1]]).join(",");

// from parts.js, as it is
const FULL = { maxWidth: "infinity", maxHeight: "infinity" };
const system = ({ ground = { light: "#FFFFFF", dark: "#1F1F1F" }, well = { light: "#F4F4F4", dark: "#2C2C2C" }, ink = { light: "#1A1A1A", dark: "#EFEFEF" }, gray = { light: "#1A1A1AB3", dark: "#EFEFEFB3" }, accent = ink, muted = { light: "#1A1A1A9E", dark: "#EFEFEF8C" } } = {}) => {
  const t = (s, font, weight, o = {}) => Text(String(s), { font, weight, color: ink, lineLimit: 1, ...o }), pill = (label, color, { icon, font = 15, ...o }) => HStack({ spacing: 6, clip: "capsule", ...o }, icon ? Icon(icon, { font: 17, weight: "semibold", color }) : null, t(label, font, "semibold", { color, padding: { trailing: icon ? 4 : 0 } }));
  return { ground, well, ink, gray, accent, muted, t, second: (s, font = 15, o = {}) => t(s, font, "regular", { color: gray, ...o }),
    main: (label, action, args, o) => Button({ action, args, hidden: o?.hidden }, pill(label, ground, { height: 40, padding: { horizontal: 16 }, background: ink, ...o, hidden: undefined })),
    quiet: (label, action, args, o) => Button({ action, args, hidden: o?.hidden }, pill(label, ink, { height: 32, padding: { horizontal: 12 }, border: { color: { color: ink, opacity: 0.2 }, width: 1 }, ...o, hidden: undefined })),
    round: (icon, label, action, args, o) => Button({ action, args, hidden: o?.hidden }, Icon(icon, { label, font: 17, color: gray, width: 32, height: 32, ...o, hidden: undefined })),
    tile: (name, o = {}) => Icon(name, { font: 20, color: accent, width: 36, height: 36, background: well, cornerRadius: 12, ...o }),
    hero: (label, value, font = 34, o = {}) => VStack({ align: "leading", spacing: 2 }, t(label, 15, "regular", { color: gray }), t(value, font, "bold", { contentTransition: "numericText", accentable: true, ...o })),
    pair: (title, line, font = 15, o = {}) => VStack({ align: "leading", spacing: font > 13 ? 6 : 4, maxWidth: "infinity", frameAlign: "leading" }, t(title, font, "semibold", o), line ? t(line, font, "regular", { color: gray, ...o }) : null),
    chip: (value, font = 15, o = {}) => t(value, font, "bold", { color: ground, background: accent, cornerRadius: 10, height: 36, padding: { horizontal: 8 }, ...o }),
    box: (o, ...kids) => VStack({ align: "leading", spacing: 6, padding: 12, background: well, cornerRadius: 16, ...o }, kids),
    root: { containerBackground: { linear: [ground, ground] }, tint: accent, color: ink, lineGap: 3, padding: 4, ...FULL } }; };

const P = (light, dark) => ({ light, dark }), LEFT = { maxWidth: "infinity", frameAlign: "leading" };
const S = system({ ground: P("#9E0117", "#69040D"), well: P("#810010", "#4F0107"), ink: P("#FFFFFF", "#FFFFFF"), gray: P("#FFFFFFC7", "#FFFFFFB8"), accent: P("#FFD57B", "#FFD57B"), muted: P("#FFFFFFBF", "#FFFFFF9E") });
const { t, second, quiet, round, ink, ground, accent, muted } = S;
const first = { k: 0, s: 0, sec: "A", sel: 0 }; fresh(first);

widget = {
  layout: 2,
  initialState: first,   // k: category, s: style, bpm, sec: "A" or "B", ch: 8 bars of [root, type], sel: the bar being edited
  actions: {
    cat(ctx, a) { const s = ctx.state; s.k = (s.k + a.by + CATS.length) % CATS.length; s.s = 0; fresh(s); },
    sty(ctx, a) { const s = ctx.state, n = CATS[s.k][2].length; s.s = (s.s + a.by + n) % n; fresh(s); },
    pickSty(ctx, a) { const s = ctx.state; s.s = Math.min(a.i, CATS[s.k][2].length - 1); fresh(s); },
    bpm(ctx, a) { const s = ctx.state; s.bpm = Math.max(40, Math.min(240, s.bpm + a.by)); },
    sec(ctx, a) { ctx.state.sec = a.to; },
    pick(ctx, a) { ctx.state.sel = a.i; },
    root(ctx, a) { const s = ctx.state; s.ch = s.ch.map((c, i) => (i === s.sel ? [(c[0] + a.by + 12) % 12, c[1]] : c)); },
    type(ctx) { const s = ctx.state; s.ch = s.ch.map((c, i) => (i === s.sel ? [c[0], (c[1] + 1) % TYPES.length] : c)); },
    reset(ctx) { fresh(ctx.state, true); },
  },
  leftOut: { small: ["cat", "sty", "pickSty", "bpm", "sec", "pick", "root", "type"], medium: ["cat", "pickSty", "bpm", "sec", "pick", "root", "type"], large: ["pickSty"] },
  render(ctx) {
    const f = ctx.family, s = ctx.state, W = ctx.width - 40, H = ctx.height - 40, st = styleOf(s.k, s.s), cat = CATS[s.k][1];
    const changed = s.bpm !== st.bpm || s.ch.some((c, i) => c[0] !== st.ch[i][0] || c[1] !== st.ch[i][1]);
    const arrows = (action, what) => HStack({ spacing: 8 }, round("caret-left", "Previous " + what, action, { by: -1 }), round("caret-right", "Next " + what, action, { by: 1 }));
    const open = (h, label) => Link(linkOf(s), HStack({ spacing: 6, height: h, maxWidth: "infinity", background: ink, clip: "capsule", margin: { horizontal: -4 } },
      Icon("play", { font: 17, style: "fill", color: ground }), t(label, 15, "semibold", { color: ground, padding: { trailing: 4 } })));
    const catRow = () => HStack({ spacing: 8, height: 32 }, second(cat, 15, LEFT), arrows("cat", "category"));
    const styleRow = () => HStack({ spacing: 8, height: 40 }, t(st.name, 20, "bold", { minScale: 0.8, accentable: true, ...LEFT }), arrows("sty", "style"));
    const secKey = x => Button({ action: "sec", args: { to: x } }, t(x, 15, "semibold", { color: s.sec === x ? ground : ink, width: 32, height: 32, textAlign: "center", background: s.sec === x ? ink : "clear",
      border: s.sec === x ? undefined : { color: { color: ink, opacity: 0.35 }, width: 1 }, cornerRadius: 8 }));
    const tempoRow = () => HStack({ spacing: 8, height: 32 }, round("minus", "Slower", "bpm", { by: -2 }, { frameAlign: "leading" }), t(s.bpm + " bpm", 17, "semibold", { width: 76, textAlign: "center", contentTransition: "numericText" }),
      round("plus", "Faster", "bpm", { by: 2 }), Spacer({ minLength: 0 }), secKey("A"), secKey("B"));
    // The chord chart: 2 lines of 4 bars between bar lines, a double bar at the end. Each bar picks itself for editing.
    const barLine = (h, last, end) => HStack({ spacing: 3 }, Rectangle({ fill: { color: ink, opacity: 0.45 }, width: 1.5, height: h }), last ? Rectangle({ fill: end ? ink : "clear", width: 4, height: h }) : null);
    // A bar: its chord at the leading edge (8 in after a bar line), the bar being edited in gold with a bar under it.
    const cell = (i, w, h) => Button({ action: "pick", args: { i } }, VStack({ align: "leading", spacing: 4, width: w, height: h, padding: { leading: i % 4 ? 8 : 0 } },
      t(chordName(s.ch[i]), 20, "bold", { color: i === s.sel ? accent : ink, minScale: 0.75, label: "Bar " + (i + 1) + ", " + chordName(s.ch[i]) + (i === s.sel ? ", editing" : ""), maxWidth: "infinity", frameAlign: "leading" }),
      Capsule({ fill: accent, width: 24, height: 4, hidden: i !== s.sel })));
    const chart = (w, h) => { const lh = (h - 8) / 2, cw = Math.floor((w - 3 * 1.5 - 8.5) / 4);
      return VStack({ align: "leading", spacing: 8, width: w, height: h }, [0, 4].map(o => HStack({ spacing: 0, height: lh, maxWidth: "infinity", frameAlign: "leading" },
        [0, 1, 2, 3].map(j => [cell(o + j, cw, lh), barLine(lh * 0.7, j === 3, o === 4 && j === 3)])))); };
    const c = s.ch[s.sel];
    const resetKey = () => round("arrow-counter-clockwise", "Back to the style's chords and tempo", "reset", {}, { hidden: !changed });
    const editRow = () => HStack({ spacing: 6, height: 36 }, second("Bar " + (s.sel + 1), 15, { width: 48, frameAlign: "leading" }),
      round("caret-left", "Lower root", "root", { by: -1 }), t(ROOTS[c[0]], 17, "semibold", { width: 28, textAlign: "center" }), round("caret-right", "Raise root", "root", { by: 1 }),
      quiet(WORDS[c[1]], "type", {}, { width: 94 }), Spacer({ minLength: 0 }), resetKey());
    const styleList = () => List({ id: "styles", spacing: 0 }, Header({ height: 40, padding: { bottom: 8 } }, t("Styles in " + cat, 17, "semibold", { minScale: 0.8, ...LEFT })),
      CATS[s.k][2].map((_, i) => { const o = styleOf(s.k, i), on = i === s.s;
        return Button({ action: "pickSty", args: { i } }, HStack({ spacing: 8, height: 36, maxWidth: "infinity" }, Icon(on ? "check" : "circle", { font: 17, color: on ? accent : muted, label: on ? "Picked" : "Not picked" }),
          t(o.name, 15, on ? "semibold" : "regular", { color: on ? accent : ink, ...LEFT }), second(o.bpm + " bpm", 15, { fixedSize: true }))); }));
    const root = { ...S.root, design: "rounded" };

    if (f === "small") return VStack({ ...root, align: "leading", spacing: 0 },
      VStack({ align: "leading", spacing: 4 }, t(st.name, 15, "semibold", { lineLimit: 2, accentable: true, ...LEFT }), second(cat, 13, { minScale: 0.8, ...LEFT })),
      Spacer({ minLength: 8 }), HStack({ spacing: 8 }, open(36, "Open"), changed ? resetKey() : null));
    // Medium: the 8 bars in one line, with short chord names so each fits its eighth of the width.
    const short = c => ROOTS[c[0]] + ["", "m", "7", "m7", "M7", "s4", "s2", "°"][c[1]];
    if (f === "medium") return VStack({ ...root, align: "leading", spacing: 6 },
      HStack({ spacing: 8, height: 32 }, t(st.name, 17, "semibold", { minScale: 0.8, accentable: true, ...LEFT }), resetKey(), arrows("sty", "style")),
      second(cat + " · " + s.bpm + " bpm", 15, LEFT),
      HStack({ spacing: 0, height: 16 }, s.ch.map(x => t(short(x), 13, "semibold", { width: W / 8, frameAlign: "leading" }))),
      open(36, "Open in Phrase Station"));
    if (f === "extraWide") { const cw = (W - 32) / 2;
      return HStack({ ...root, spacing: 32, align: "top" },
        VStack({ spacing: 6, width: cw, maxHeight: "infinity" }, catRow(), styleRow(), tempoRow(), styleList()),
        VStack({ spacing: 6, width: cw, maxHeight: "infinity" }, chart(cw, H - 36 - 40 - 12), editRow(), open(40, "Open in Phrase Station"))); }
    const top = [catRow(), styleRow(), tempoRow(), chart(W, 108), editRow(), open(40, "Open in Phrase Station")];
    if (f === "extraLarge") return VStack({ ...root, spacing: 6 }, top, styleList());
    return VStack({ ...root, spacing: 6 }, catRow(), styleRow(), tempoRow(), chart(W, H - 180 - 30), editRow(), open(40, "Open in Phrase Station"));
  },
  extraWide: ctx => widget.render(ctx),
};
