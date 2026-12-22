#!/usr/bin/env bash
# Test der App gegen ein nachgebautes Gerät. Braucht node, Chromium und playwright-core.
#   PW_CORE   Pfad zu node_modules/playwright-core (Standard: im npx-Cache gesucht)
#   CHROMIUM  Pfad zu Chromium (Standard: /usr/bin/chromium)
set -euo pipefail
HIER="$(cd "$(dirname "$0")" && pwd)"; B="$(mktemp -d)"; trap 'rm -rf "$B"' EXIT
python3 -I - "$HIER/../../src/page_web.h" "$B" <<'PY'
import re, sys
s = open(sys.argv[1], encoding='utf-8').read()
html = re.search(r'R"=====\((.*)\)====="', s, re.S).group(1)
open(sys.argv[2] + '/app.html', 'w', encoding='utf-8').write(html)
open(sys.argv[2] + '/app.js', 'w', encoding='utf-8').write(re.search(r'<script>(.*)</script>', html, re.S).group(1))
PY
node --check "$B/app.js"
export PW_CORE="${PW_CORE:-$(find ~/.npm/_npx -maxdepth 3 -type d -name playwright-core -path '*node_modules*' | head -1)}"
export CHROMIUM="${CHROMIUM:-/usr/bin/chromium}"
node "$HIER/test_app.js" "$B/app.html"
