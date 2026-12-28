#!/usr/bin/env bash
# Erzeugt die Trägerplatine komplett neu und prüft sie:
#   Bibliothek (Symbole, SMD-Footprints) → Schaltplan (ERC) → Platine (Platzierung) → Routing (Freerouting) → DRC mit Schaltplanabgleich
#   → Fertigungsdaten für JLCPCB (Gerber + Bohrdaten als ZIP, BOM, CPL), Schaltplan-PDF und Ansichten.
# Aufruf: ./bauen.sh <pfad/zu/freerouting.jar>   (Freerouting: https://github.com/freerouting/freerouting/releases)
# Braucht KiCad 9 (kicad-cli, Python-Modul pcbnew) und Java 21+.
set -euo pipefail
cd "$(dirname "$0")"
JAR="${1:?Pfad zu freerouting.jar angeben}"
mkdir -p bau/kicadcfg/9.0 fertigung doku
# Eigene KiCad-Konfiguration mit den Standard-Bibliothekstabellen (die des Rechners bleibt unberührt)
cp -n /usr/share/kicad/template/sym-lib-table /usr/share/kicad/template/fp-lib-table bau/kicadcfg/9.0/ 2>/dev/null || true
export KICAD_CONFIG_HOME="$PWD/bau/kicadcfg"

# 3D-Modelle nur für die Ansichten (ohne Lizenzangabe, nicht im Repo): XIAO von Seeed, Stecker/Buchsen aus EasyEDA
[ -f "3d/XIAO-ESP32S3 v2.step" ] || werkzeug/hole_seeed.sh
[ -f "3d/CONN-SMD_XH2.54-LS-2P.step" ] || werkzeug/hole_easyeda.sh
python3 werkzeug/bibliothek.py >/dev/null
python3 werkzeug/footprints.py >/dev/null
python3 werkzeug/schaltplan.py >/dev/null
kicad-cli sch erc --exit-code-violations -o bau/erc.rpt da_traeger.kicad_sch >/dev/null || { cat bau/erc.rpt; exit 1; }
python3 werkzeug/platine.py >/dev/null
python3 werkzeug/routen.py "$JAR" 2>&1 | grep -v -E "assert|memory leak" || true
grep -q "incomplete connections [0-9]* -> 0, clearance violations [0-9]* -> 0" bau/freerouting.log || { echo "Freerouting unvollständig"; exit 1; }
# DRC: einzige erlaubte Meldung wäre Bestückungsdruck an der Platinenkante
kicad-cli pcb drc --schematic-parity --severity-all -o bau/drc.rpt da_traeger.kicad_pcb >/dev/null || true
andere=$(grep -o "^\[[a-z_]*\]" bau/drc.rpt | grep -v silk_edge_clearance || true)
grep -q "Found 0 unconnected pads" bau/drc.rpt && [ -z "$andere" ] || { cat bau/drc.rpt; exit 1; }
echo "ERC und DRC sauber"

rm -rf bau/gerber && mkdir -p bau/gerber
kicad-cli pcb export gerbers --layers F.Cu,In1.Cu,In2.Cu,B.Cu,F.Paste,B.Paste,F.Silkscreen,B.Silkscreen,F.Mask,B.Mask,Edge.Cuts \
  --subtract-soldermask -o bau/gerber/ da_traeger.kicad_pcb >/dev/null
kicad-cli pcb export drill --format excellon --excellon-separate-th --excellon-units mm -o bau/gerber/ da_traeger.kicad_pcb >/dev/null
python3 -c "import zipfile,os,sys; z=zipfile.ZipFile('fertigung/da_traeger_gerber_jlcpcb.zip','w',zipfile.ZIP_DEFLATED); [z.write(os.path.join('bau/gerber',f),f) for f in sorted(os.listdir('bau/gerber'))]"
kicad-cli pcb export pos --format csv --units mm --side front --smd-only -o bau/pos.csv da_traeger.kicad_pcb >/dev/null
python3 werkzeug/jlcpcb.py bau/pos.csv fertigung
kicad-cli sch export pdf -o doku/da_traeger_schaltplan.pdf da_traeger.kicad_sch >/dev/null
for s in top bottom; do
  kicad-cli pcb render --side $s --width 1000 --height 1400 --quality high -o doku/platine_$s.png da_traeger.kicad_pcb >/dev/null
done
kicad-cli pcb render --side front --width 1400 --height 700 --quality high --zoom 1.8 -o doku/platine_seite.png da_traeger.kicad_pcb >/dev/null
# 1:1-Ausdruck der Oberseite (Pads aus der Lötstoppmaske, Bestückungsdruck, Kontur) zum Gegenhalten von XIAO und Steckern vor der Bestellung
kicad-cli pcb export pdf --layers F.Mask,F.Silkscreen,Edge.Cuts --mode-single --black-and-white --include-border-title \
  --drill-shape-opt 2 -o doku/platine_1zu1.pdf da_traeger.kicad_pcb >/dev/null
# Bestückungszeichnung der Oberseite (SMD-Teile für JLCPCB hervorgehoben)
CHROMIUM="${CHROMIUM:-chromium}" python3 werkzeug/bestueckung.py >/dev/null
# Bemaßte Zeichnung der Befestigungslöcher (SVG 1:1, PNG, PDF A4 1:1) mit Chromium
python3 werkzeug/bohrbild.py >/dev/null
CHROM="${CHROMIUM:-chromium}"
C="--headless --no-sandbox --disable-gpu --allow-file-access-from-files --hide-scrollbars"
"$CHROM" $C --window-size=2500,3500 --screenshot=doku/befestigung.png "file://$PWD/werkzeug/bohrbild/png.html" 2>/dev/null
"$CHROM" $C --no-pdf-header-footer --print-to-pdf=doku/befestigung.pdf "file://$PWD/werkzeug/bohrbild/pdf.html" 2>/dev/null
echo "Fertig: fertigung/ und doku/"
