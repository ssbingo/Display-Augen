#!/usr/bin/env python3
# Leiterbahnen mit Freerouting (Autorouter, GPL-3) ziehen, danach GND-Flächen auf beiden Lagen und Stitching-Vias.
# Aufruf: python3 routen.py <freerouting.jar>
import math
import os
import re
import subprocess
import sys

import pcbnew

from bauteile import BREITE, HOEHE, MASSE, PROJEKT

HIER = os.path.dirname(os.path.abspath(__file__))
PROJ = os.path.dirname(HIER)
BAU = os.path.join(PROJ, 'bau')
X0 = Y0 = 100.0
RAND = 0.5                  # Abstand der Masseflächen vom Platinenrand


def P(x, y):
    return pcbnew.VECTOR2I(pcbnew.FromMM(X0 + x), pcbnew.FromMM(Y0 + y))


def ohne_masse(dsn):
    """GND aus der Netzliste des Routers nehmen: Masse kommt über die Flächen."""
    t = open(dsn, encoding='utf-8').read()
    t, n = re.subn(r'\(net\s+"?%s"?\s*\(pins[^)]*\)\s*\)' % re.escape(MASSE), '', t)
    assert n == 1, 'GND-Netz im DSN nicht gefunden'
    t = re.sub(r'(\(class\s+\S+[^()]*?)\s"?%s"?(?=[\s)])' % re.escape(MASSE), r'\1', t)
    open(dsn, 'w', encoding='utf-8').write(t)


def flaeche(b, layer, netz):
    z = pcbnew.ZONE(b)
    z.SetLayer(layer)
    z.SetNet(netz)
    for x, y in [(RAND, RAND), (BREITE - RAND, RAND), (BREITE - RAND, HOEHE - RAND), (RAND, HOEHE - RAND)]:
        z.AppendCorner(P(x, y), -1)
    z.SetLocalClearance(pcbnew.FromMM(0.3))
    z.SetMinThickness(pcbnew.FromMM(0.25))
    z.SetPadConnection(pcbnew.ZONE_CONNECTION_THERMAL)
    z.SetThermalReliefGap(pcbnew.FromMM(0.4))
    z.SetThermalReliefSpokeWidth(pcbnew.FromMM(0.5))
    z.SetIslandRemovalMode(pcbnew.ISLAND_REMOVAL_MODE_ALWAYS)
    b.Add(z)
    return z


def abstand_ok(b, pos, radius, netcode):
    """Ein Via an pos kollidiert mit nichts Fremdem (Bahnen, Pads, Vias, Bohrungen, Bauteilflächen)."""
    frei = pcbnew.FromMM(0.35) + radius
    for t in b.GetTracks():
        if t.GetNetCode() == netcode and t.Type() != pcbnew.PCB_VIA_T:
            continue
        if t.Type() == pcbnew.PCB_VIA_T:
            if (t.GetPosition() - pos).EuclideanNorm() < frei + t.GetWidth(pcbnew.F_Cu) // 2 + pcbnew.FromMM(0.2):
                return False
        else:
            sh = t.GetEffectiveShape()
            if sh.Collide(pcbnew.SHAPE_CIRCLE(pos, int(frei)), int(t.GetWidth() // 2)):
                return False
    for fp in b.GetFootprints():
        if fp.GetReference().startswith('H') and (fp.GetPosition() - pos).EuclideanNorm() < pcbnew.FromMM(3.2 + 0.6) + radius:
            return False                           # Sperrfläche Schraube/Einpresshülse
        if fp.GetCourtyard(pcbnew.F_Cu).OutlineCount() and fp.GetCourtyard(pcbnew.F_Cu).Contains(pos) \
                and fp.GetReference().startswith(('U', 'D', 'R', 'C')):
            return False                           # nicht unter SMD-Bauteile und den XIAO
        for pad in fp.Pads():
            if (pad.GetPosition() - pos).EuclideanNorm() < frei + max(pad.GetSize().x, pad.GetSize().y) // 2 + pcbnew.FromMM(0.3):
                return False
    return True


def main():
    jar = sys.argv[1]
    os.makedirs(BAU, exist_ok=True)
    pfad = os.path.join(PROJ, PROJEKT + '.kicad_pcb')
    b = pcbnew.LoadBoard(pfad)
    for t in list(b.GetTracks()):
        b.Remove(t)
    for z in list(b.Zones()):
        if not z.GetIsRuleArea():                  # Sperrflächen aus platine.py bleiben
            b.Remove(z)
    dsn, ses = os.path.join(BAU, PROJEKT + '.dsn'), os.path.join(BAU, PROJEKT + '.ses')
    assert pcbnew.ExportSpecctraDSN(b, dsn), 'DSN-Export fehlgeschlagen'
    ohne_masse(dsn)
    if os.path.exists(ses):
        os.remove(ses)
    subprocess.run(['java', '-Djava.awt.headless=true', '-jar', jar, '-de', dsn, '-do', ses, '-mp', '40', '-mt', '1',
                    '--gui.enabled=false'], check=True, stdout=open(os.path.join(BAU, 'freerouting.log'), 'w'),
                   stderr=subprocess.STDOUT, timeout=1800)
    assert pcbnew.ImportSpecctraSES(b, ses), 'SES-Import fehlgeschlagen'

    gnd = b.GetNetInfo().GetNetItem(MASSE)
    zonen = [flaeche(b, pcbnew.F_Cu, gnd), flaeche(b, pcbnew.B_Cu, gnd)]
    filler = pcbnew.ZONE_FILLER(b)
    filler.Fill(b.Zones())
    zonen = [z for z in b.Zones() if not z.GetIsRuleArea()]

    # Stitching-Vias im 3-mm-Raster, nur wo beide Masseflächen Kupfer haben und nichts Fremdes in der Nähe ist
    via_d, via_b = pcbnew.FromMM(0.7), pcbnew.FromMM(0.35)
    n = 0
    schritt = 3.0
    y = 2.0
    while y <= HOEHE - 2.0:
        x = 2.0
        while x <= BREITE - 2.0:
            pos = P(x, y)
            if all(z.HitTestFilledArea(z.GetLayer(), pos, pcbnew.FromMM(0.6)) for z in zonen) and abstand_ok(b, pos, via_d // 2, gnd.GetNetCode()):
                v = pcbnew.PCB_VIA(b)
                v.SetPosition(pos)
                v.SetWidth(pcbnew.F_Cu, via_d)
                v.SetDrill(via_b)
                v.SetNet(gnd)
                b.Add(v)
                n += 1
            x += schritt
        y += schritt
    filler.Fill(b.Zones())
    pcbnew.SaveBoard(pfad, b)
    print('Stitching-Vias:', n)


if __name__ == '__main__':
    main()
