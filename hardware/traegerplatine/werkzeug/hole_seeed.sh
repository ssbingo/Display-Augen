#!/usr/bin/env bash
# Holt das 3D-Modell "XIAO-ESP32S3 v2.step" aus dem Seeed-Wiki → 3d/ (nur für die Ansichten in doku/;
# ohne Lizenzangabe, darum nicht im Repo, siehe .gitignore).
set -euo pipefail
HIER="$(cd "$(dirname "$0")" && pwd)"; PROJ="$(dirname "$HIER")"
TMP="$(mktemp -d)"; trap 'rm -rf "$TMP"' EXIT
curl -sSfL -o "$TMP/modell.zip" "https://files.seeedstudio.com/wiki/SeeedStudio-XIAO-ESP32S3/res/seeed-studio-xiao-esp32s3-3d_model.zip"
mkdir -p "$PROJ/3d"
unzip -o -j -q "$TMP/modell.zip" "XIAO-ESP32S3 v2.step" -d "$PROJ/3d"
echo "870ad45c7af5d92324cec4c6ae65fbf86e3b049d5a97ab9ffd9039ebd73455dd  $PROJ/3d/XIAO-ESP32S3 v2.step" | sha256sum -c -
