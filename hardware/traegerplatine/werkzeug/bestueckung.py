#!/usr/bin/env python3
# Bestückungszeichnung der Oberseite (doku/bestueckung.png): von JLCPCB bestückte SMD-Teile gelb hinterlegt,
# Lötpaste grau, Gehäuseumrisse, Modulumrisse und Polarität aus der Fab-Lage blau.
# Aufruf aus bauen.sh (KICAD_CONFIG_HOME gesetzt).
import os
import re
import subprocess
import sys

import pcbnew

HIER = os.path.dirname(os.path.abspath(__file__))
PROJ = os.path.dirname(HIER)
sys.path.insert(0, HIER)
from bauteile import BREITE, HOEHE, LCSC, PROJEKT, VERSION  # noqa: E402

BAU = os.path.join(PROJ, 'bau', 'bestueckung')
# Lage, Farbe – in dieser Reihenfolge übereinander gelegt
FARBEN = [('User_1', '#ffd75e'), ('F_Silkscreen', '#c9cfc9'), ('F_Paste', '#7d7d7d'), ('F_Fab', '#123a8c'),
          ('Edge_Cuts', '#000000')]


def main():
    os.makedirs(BAU, exist_ok=True)
    b = pcbnew.LoadBoard(os.path.join(PROJ, PROJEKT + '.kicad_pcb'))
    for f in list(b.GetFootprints()):
        if f.GetReference() not in LCSC:
            continue
        c = f.GetCourtyard(pcbnew.F_CrtYd)
        bb = c.BBox() if c.OutlineCount() else f.GetBoundingBox(False)
        r = pcbnew.PCB_SHAPE(b)
        r.SetShape(pcbnew.SHAPE_T_RECT)
        r.SetLayer(pcbnew.User_1)
        r.SetStart(bb.GetOrigin())
        r.SetEnd(bb.GetEnd())
        r.SetFilled(True)
        r.SetWidth(0)
        b.Add(r)
    kopie = os.path.join(BAU, 'b.kicad_pcb')
    b.Save(kopie)
    subprocess.run(['kicad-cli', 'pcb', 'export', 'svg', '--black-and-white',
                    '--layers', 'F.Fab,F.Paste,Edge.Cuts,User.1,F.Silkscreen', '--mode-multi', '--page-size-mode', '2',
                    '--exclude-drawing-sheet', '--sketch-pads-on-fab-layers', '-o', BAU + '/', kopie],
                   check=True, stdout=subprocess.DEVNULL)
    for n, farbe in FARBEN:
        s = open(os.path.join(BAU, 'b-%s.svg' % n), encoding='utf-8').read()
        open(os.path.join(BAU, 'c-%s.svg' % n), 'w', encoding='utf-8').write(re.sub(r'#[0-9A-Fa-f]{6}', farbe, s))
    n_teile = len(LCSC)
    breite = 1100
    hoehe = round(breite * HOEHE / BREITE)
    bilder = ''.join('<img src="c-%s.svg">' % n for n, _ in FARBEN)
    html = '''<html><head><meta charset="utf-8"><style>
body{margin:0;background:#fff;font-family:DejaVu Sans,Arial,sans-serif;width:1800px}
h1{font-size:40px;margin:30px 40px 8px}p{font-size:24px;margin:4px 40px;color:#333}
.st{position:relative;width:%dpx;height:%dpx;margin:20px 350px}.st img{position:absolute;left:0;top:0;width:%dpx}
.lg{font-size:26px;margin:10px 40px}.lg span{display:inline-block;width:34px;height:22px;vertical-align:middle;margin:0 10px 0 30px;border:1px solid #888}
</style></head><body>
<h1>Bestückung durch JLCPCB – Oberseite</h1>
<p>Display-Augen Trägerplatine v%s · %d SMD-Teile von JLCPCB, auch Stecker und Buchsenleisten · XIAO und DFPlayer nur aufstecken</p>
<div class="lg"><span style="background:#ffd75e"></span>von JLCPCB bestückt<span style="background:#7d7d7d"></span>Lötpaste (SMD-Pads)<span style="background:#fff;border-color:#123a8c;border-width:3px"></span>Gehäuseumriss, Wert, Polarität</div>
<div class="st">%s</div></body></html>''' % (breite, hoehe + 26, breite, VERSION, n_teile, bilder)
    seite = os.path.join(BAU, 'vorschau.html')
    open(seite, 'w', encoding='utf-8').write(html)
    subprocess.run([os.environ.get('CHROMIUM', 'chromium'), '--headless', '--no-sandbox', '--disable-gpu',
                    '--allow-file-access-from-files', '--hide-scrollbars', '--window-size=1800,%d' % (hoehe + 300),
                    '--screenshot=' + os.path.join(PROJ, 'doku', 'bestueckung.png'), 'file://' + seite],
                   check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    print(os.path.join(PROJ, 'doku', 'bestueckung.png'))


if __name__ == '__main__':
    main()
