#!/usr/bin/env bash
# Vorschau der Augen auf dem PC: übersetzt den echten Zeichencode aus src/main.cpp, src/kawaii.h und src/da_*.h
# (ohne Displays und DMA) und schreibt PNG-Bilder. Aufruf: outils_da/vorschau/vorschau.sh [Ausgabeordner]
# Ein Bild: <build>/vorschau stil(0 realistisch,1 manga,2 chibi) vorne(0/1) brauen(0/1) ausdruck(0..4) auge(0/1) blick_y lid datei.ppm [#lidfarbe]
# Braucht g++ und python3 mit Pillow.
set -euo pipefail
HIER="$(cd "$(dirname "$0")" && pwd)"; SRC="$HIER/../../src"
AUS="${1:-$HIER/ausgabe}"; B="$(mktemp -d)"; trap 'rm -rf "$B"' EXIT
mkdir -p "$AUS"
awk '/^\/\/ -+ état de l.animation/{p=1} /^static uint32_t usCalc/{p=0} p' "$SRC/main.cpp" > "$B/teil1.inc"
awk '/^struct Cadre \{/{p=1} /^\/\/ Envoi d.une image calculée par bandes/{p=0} p' "$SRC/main.cpp" > "$B/teil2.inc"
awk '/^static Cadre cadreR;/{p=1} /^#include "kawaii.h"/{p=0} p' "$SRC/main.cpp" > "$B/teil3.inc"
g++ -std=gnu++17 -O2 -w -I "$HIER/stub" -I "$SRC" -I "$B" "$HIER/vorschau.cpp" -o "$B/vorschau"
cd "$B"
NAMEN=(neutral froh besorgt skeptisch vertraeumt)
for st in 0 1 2; do for e in 0 1 2 3 4; do ./vorschau $st 0 1 $e 0 0 0 "s${st}_e${e}.ppm"; done; done
./vorschau 0 0 0 0 0 0 0 ohne.ppm
python3 -I - "$AUS" <<'PY'
import sys, glob
from PIL import Image, ImageDraw, ImageFont
try: f = ImageFont.truetype('DejaVuSans.ttf', 13)
except OSError: f = ImageFont.load_default()
aus = sys.argv[1]; stile = ['realistisch', 'manga', 'chibi']; namen = ['neutral', 'froh', 'besorgt', 'skeptisch', 'verträumt']
o = Image.new('RGB', (5 * 250 + 10, 3 * 272 + 10), (11, 15, 30)); d = ImageDraw.Draw(o)
for s in range(3):
    for e in range(5):
        x, y = 10 + e * 250, 10 + s * 272
        o.paste(Image.open(f's{s}_e{e}.ppm'), (x, y)); d.text((x + 4, y + 246), f'{stile[s]} – {namen[e]}', fill=(220, 220, 235), font=f)
o.save(f'{aus}/brauen.png'); Image.open('ohne.ppm').save(f'{aus}/ohne_brauen.png')
print(f'{aus}/brauen.png')
PY
