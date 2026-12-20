#!/usr/bin/env bash
# Builds the two C64 programs into dist/QY64/.
#   PHRASE64V.PRG  full version (instrument menu on V)
#   PHRASE64.PRG   fallback without the instrument menu (more free memory)
# Needs cc65 (cl65 on PATH). Use version 2.19: the full program ends only a
# few dozen bytes below the $A000 limit and other versions generate different
# code sizes.
set -euo pipefail
cd "$(dirname "$0")"
SRC=src
OUT=../dist/QY64
mkdir -p "$OUT"

command -v cl65 >/dev/null || { echo "cl65 not found. Install cc65 2.19 (see README.md)."; exit 1; }
echo "compiler: $(cl65 --version 2>&1)"

TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

build() {   # build <source.c> <OUTPUT.PRG>
  cp "$SRC/$1" "$TMP/phrase64.c"
  cp "$SRC"/ultimate_lib.c "$SRC"/ultimate_lib.h "$SRC"/styles_meta.h "$TMP/"
  ( cd "$TMP" && rm -f ./*.o && cl65 -t c64 -Os -m "$2.map" -o "$2" phrase64.c ultimate_lib.c )
  cp "$TMP/$2" "$OUT/$2"
  python3 - "$OUT/$2" <<'PY'
import sys
d = open(sys.argv[1], 'rb').read()
end = (d[0] | (d[1] << 8)) + len(d) - 3
ok = end < 0xA000
print("  %-14s %6d bytes  ends $%04X  %s  (%d bytes spare)" % (sys.argv[1].split('/')[-1], len(d), end, "OK" if ok else "PAST $A000 - WILL NOT RUN", 0xA000 - 1 - end))
sys.exit(0 if ok else 1)
PY
}

build phrase64_full.c PHRASE64V.PRG
build phrase64_safe.c PHRASE64.PRG

# Logic tests that run on this computer, not the C64.
if command -v cc >/dev/null; then
  cc -o "$TMP/host_test" "$SRC/host_test.c" 2>/dev/null && "$TMP/host_test" | tail -1
fi
echo "C64 programs are in dist/QY64/"
