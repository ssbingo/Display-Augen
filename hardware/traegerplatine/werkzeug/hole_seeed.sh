#!/usr/bin/env bash
# Holt die Seeed-Dateien für den XIAO ESP32-S3:
#  - Original-Footprint XIAO-ESP32-S3-DIP (OPL_Kicad_Library, CC BY-SA 4.0) → nur für werkzeug/bibliothek.py
#  - 3D-Modell "XIAO-ESP32S3 v2.step" aus dem Seeed-Wiki → 3d/ (ohne Lizenzangabe, darum nicht im Repo, siehe .gitignore)
set -euo pipefail
HIER="$(cd "$(dirname "$0")" && pwd)"; PROJ="$(dirname "$HIER")"
COMMIT=b0035c51eb0348bb3e165fdb2f2765fa3d1d17bd
TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT
curl -sSfL -o "$PROJ/werkzeug/XIAO-ESP32-S3-DIP.original.kicad_mod" \
  "https://raw.githubusercontent.com/Seeed-Studio/OPL_Kicad_Library/$COMMIT/Seeed%20Studio%20XIAO%20Series%20Library/XIAO-ESP32-S3-DIP.kicad_mod"
curl -sSfL -o "$TMP/modell.zip" "https://files.seeedstudio.com/wiki/SeeedStudio-XIAO-ESP32S3/res/seeed-studio-xiao-esp32s3-3d_model.zip"
mkdir -p "$PROJ/3d"
unzip -o -j -q "$TMP/modell.zip" "XIAO-ESP32S3 v2.step" -d "$PROJ/3d"
echo "870ad45c7af5d92324cec4c6ae65fbf86e3b049d5a97ab9ffd9039ebd73455dd  $PROJ/3d/XIAO-ESP32S3 v2.step" | sha256sum -c -
