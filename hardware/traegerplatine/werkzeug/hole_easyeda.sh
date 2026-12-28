#!/usr/bin/env bash
# Holt die 3D-Modelle der SMD-Stecker und Buchsenleisten aus dem EasyEDA/LCSC-Katalog (easyeda2kicad, in einer
# eigenen venv unter bau/). Nur für die Ansichten in doku/; ohne Lizenzangabe, darum nicht im Repo (3d/ in .gitignore).
set -euo pipefail
HIER="$(cd "$(dirname "$0")" && pwd)"; PROJ="$(dirname "$HIER")"
V="$PROJ/bau/easyeda-venv"; T="$(mktemp -d)"; trap 'rm -rf "$T"' EXIT
[ -x "$V/bin/easyeda2kicad" ] || { python3 -m venv "$V" && "$V/bin/pip" install -q easyeda2kicad; }
mkdir -p "$T/lib" "$PROJ/3d"
for c in C146125 C146126 C146131 C46635843 C55218892; do
  (cd "$T" && "$V/bin/easyeda2kicad" --lcsc_id "$c" --3d --output ./lib/ee --overwrite >/dev/null 2>&1)
done
cp "$T"/lib/ee.3dshapes/*.step "$PROJ/3d/"
