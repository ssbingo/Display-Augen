#!/usr/bin/env python3
# Erzeugt da_traeger.kicad_pcb: Umriss 50 x 70 mm, 4 Lagen, Bauteile mit Netzen aus bauteile.py, Modulumrisse, Beschriftung.
# Pinnamen der Stecker werden aus der Lage der Pads berechnet (oben kurz, unten auf der Rückseite vollständig).
# Die Leiterbahnen kommen danach aus routen.py (Freerouting), die Masseflächen ebenfalls dort.
import math
import os

import pcbnew

from bauteile import BAUTEILE, BREITE, HOEHE, LOCH, NUR_SCHALTPLAN, PROJEKT, UMRISSE, VERSION, uid

HIER = os.path.dirname(os.path.abspath(__file__))
PROJ = os.path.dirname(HIER)
FPLIB = '/usr/share/kicad/footprints'
X0 = Y0 = 100.0          # Lage der Platine im KiCad-Blatt
ECKE = 2.0               # Eckradius
SPERR_R = 3.2            # Radius der kupferfreien Zone um die M3-Löcher


def P(x, y):
    return pcbnew.VECTOR2I(pcbnew.FromMM(X0 + x), pcbnew.FromMM(Y0 + y))


def bib_pfad(lib):
    if lib == 'da_traeger':
        return os.path.join(PROJ, 'bibliothek', lib + '.pretty')
    return os.path.join(FPLIB, lib + '.pretty')


def linie(b, a, e, layer=pcbnew.Edge_Cuts, breite=0.1):
    s = pcbnew.PCB_SHAPE(b)
    s.SetShape(pcbnew.SHAPE_T_SEGMENT)
    s.SetStart(a)
    s.SetEnd(e)
    s.SetLayer(layer)
    s.SetWidth(pcbnew.FromMM(breite))
    b.Add(s)


def bogen(b, a, m, e):
    s = pcbnew.PCB_SHAPE(b)
    s.SetShape(pcbnew.SHAPE_T_ARC)
    s.SetArcGeometry(a, m, e)
    s.SetLayer(pcbnew.Edge_Cuts)
    s.SetWidth(pcbnew.FromMM(0.1))
    b.Add(s)


def text(b, t, x, y, groesse=1.0, layer=pcbnew.F_SilkS, links=False, rechts=False, winkel=0, dicke=None):
    tx = pcbnew.PCB_TEXT(b)
    tx.SetText(t)
    tx.SetPosition(P(x, y))
    tx.SetLayer(layer)
    tx.SetTextSize(pcbnew.VECTOR2I(pcbnew.FromMM(groesse), pcbnew.FromMM(groesse)))
    tx.SetTextThickness(pcbnew.FromMM(dicke or max(0.12, round(groesse * 0.15, 2))))
    if winkel:
        tx.SetTextAngleDegrees(winkel)
    if links:
        tx.SetHorizJustify(pcbnew.GR_TEXT_H_ALIGN_LEFT)
    if rechts:
        tx.SetHorizJustify(pcbnew.GR_TEXT_H_ALIGN_RIGHT)
    if layer == pcbnew.B_SilkS:
        tx.SetMirrored(True)
    b.Add(tx)


def umriss(b):
    r, w, h = ECKE, BREITE, HOEHE
    linie(b, P(r, 0), P(w - r, 0))
    linie(b, P(w, r), P(w, h - r))
    linie(b, P(w - r, h), P(r, h))
    linie(b, P(0, h - r), P(0, r))
    k = r * (1 - 0.70710678)
    bogen(b, P(w - r, 0), P(w - k, k), P(w, r))
    bogen(b, P(w, h - r), P(w - k, h - k), P(w - r, h))
    bogen(b, P(r, h), P(k, h - k), P(0, h - r))
    bogen(b, P(0, r), P(k, k), P(r, 0))


REF_LAGE = {'R1': (15.2, 33.0, 0), 'R2': (22.6, 19.6, 0), 'R3': (25.0, 19.6, 0), 'C2': (27.4, 19.6, 0),
            'D1': (21.6, 5.6, 90), 'C1': (22.4, 12.0, 90), 'D2': (19.8, 24.9, 0), 'R4': (30.2, 24.9, 0),
            'C3': (21.8, 33.0, 0), 'C4': (19.4, 33.0, 0), 'SW1': (31.6, 30.7, 0),
            'R5': (27.0, 54.9, 90), 'C5': (21.6, 54.9, 90), 'C6': (24.1, 54.9, 90)}

# Pinnamen je Stecker: oben (kurz, wo Platz ist) und unten (Rückseite, vollständig), Abstand vom Pad nach innen
DISP = ['VCC', 'GND', 'SCL', 'SDA', 'DC', 'CS', 'RST', 'BLK']
PINTEXT = {'J1': (DISP, DISP), 'J2': (DISP, DISP), 'J5': (['+', '-'], ['BAT+', 'GND']), 'J7': (['+', '-'], ['BAT+', 'GND']),
           'J3': (['+', '-'], ['5V', 'GND']), 'J8': (None, ['SPK1', 'SPK2']), 'J6': (None, ['+5V', 'DIN', 'GND']),
           'J4': (None, ['VCC', 'OUT', 'GND'])}


def pad_mm(fp, nr):
    p = fp.FindPadByNumber(nr).GetPosition()
    return pcbnew.ToMM(p.x) - X0, pcbnew.ToMM(p.y) - Y0


def main():
    ziel = os.path.join(PROJ, PROJEKT + '.kicad_pcb')
    b = pcbnew.NewBoard(ziel)
    netze, fps = {}, {}

    def netz(name):
        if not name.startswith('+') and name != 'GND':
            name = '/' + name                      # lokale Labels im Schaltplan heißen /NAME
        if name not in netze:
            ni = pcbnew.NETINFO_ITEM(b, name)
            b.Add(ni)
            netze[name] = ni
        return netze[name]

    teile = [(ref, wert, fp_id, pinnetze, lage) for ref, _, wert, fp_id, pinnetze, _, lage, _ in BAUTEILE
             if ref not in NUR_SCHALTPLAN] + [(ref, '', fp_id, {}, lage) for ref, fp_id, lage in UMRISSE]
    b.SetCopperLayerCount(4)
    b.SetLayerName(pcbnew.In1_Cu, 'In1.Cu')
    b.SetLayerType(pcbnew.In1_Cu, pcbnew.LT_POWER)               # durchgehende Massefläche, nicht geroutet
    for ref, wert, fp_id, pinnetze, (x, y, w) in teile:
        lib, name = fp_id.split(':')
        fp = pcbnew.FootprintLoad(bib_pfad(lib), name)
        assert fp is not None, fp_id
        fp.SetFPID(pcbnew.LIB_ID(lib, name))
        fp.SetReference(ref)
        fp.SetValue(wert)
        fp.SetPath(pcbnew.KIID_PATH('/' + uid('sym/' + ref)))
        fp.SetPosition(P(x, y))
        fp.SetOrientationDegrees(w)
        b.Add(fp)
        for pad in fp.Pads():
            nr = pad.GetNumber()
            if nr in pinnetze:
                n = pinnetze[nr]
                if n is None:                      # offener Pin: KiCad-Name wie im Schaltplan (Steckersymbole: Pin_n)
                    n = 'unconnected-(%s-Pin_%s-Pad%s)' % (ref, nr, nr)
                    netze[n] = netze.get(n) or pcbnew.NETINFO_ITEM(b, n)
                    b.Add(netze[n])
                    pad.SetNet(netze[n])
                else:
                    pad.SetNet(netz(n))
                    if n == 'GND':                 # SMD-Masse voll an die Fläche (Wärmefallen bei kleinen Pads unnötig)
                        pad.SetLocalZoneConnection(pcbnew.ZONE_CONNECTION_FULL)
        rf = fp.Reference()
        rf.SetTextSize(pcbnew.VECTOR2I(pcbnew.FromMM(0.9), pcbnew.FromMM(0.9)))
        rf.SetTextThickness(pcbnew.FromMM(0.14))
        if ref in REF_LAGE:                        # Referenz gezielt neben das Bauteil
            rx, ry, rw = REF_LAGE[ref]
            rf.SetPosition(P(rx, ry))
            rf.SetTextAngleDegrees(rw)
        else:                                      # Stecker tragen Klartext, Löcher und Module brauchen keine Referenz
            rf.SetVisible(False)
        if ref[0] in 'JHX':                        # Stecker, Löcher, Module: Wert nicht auf der Fab-Lage (Bestückungsbild)
            fp.Value().SetVisible(False)
        fps[ref] = fp
    umriss(b)

    # Pinnamen aus der Padlage: Text zur Platinenmitte hin neben das Pad (x-Richtung) bzw. unter das Pad (y-Richtung)
    for ref, (oben, unten) in PINTEXT.items():
        fp = fps[ref]
        for i in range(len(unten)):
            px, py = pad_mm(fp, str(i + 1))
            seitlich = abs(fp.GetOrientationDegrees()) % 180 == 90       # Pinreihe senkrecht: Text links/rechts
            if seitlich:
                innen = 1 if px < BREITE / 2 else -1
                if oben:
                    text(b, oben[i], px + innen * 2.75, py, 0.8, links=innen > 0, rechts=innen < 0)
                text(b, unten[i], px + innen * 2.75, py, 0.8, layer=pcbnew.B_SilkS, links=innen < 0, rechts=innen > 0)
            else:
                text(b, unten[i], px, py + 4.6, 0.8, layer=pcbnew.B_SilkS, winkel=90)   # senkrecht: Raster 2,54 mm
    text(b, 'DISPLAY L', 14.5, 27.2, 0.8, winkel=90)
    text(b, 'DISPLAY R', 35.5, 26.6, 0.8, winkel=-90)
    for t, x, y in [('AKKU', 8.0, 7.2), ('XIAO-BAT', 41.0, 7.2), ('LAUTSPR.', 5.8, 47.9), ('5V IN', 44.2, 47.9),
                    ('NASE', 18.0, 37.6), ('PIR', 32.0, 37.7)]:
        text(b, t, x, y, 0.8)
    text(b, '3V3', 27.9, 30.7, 0.8)                 # SW1: Versorgung des PIR-Steckers wählen
    text(b, '5V', 34.8, 30.7, 0.8)
    text(b, 'USB-C', 25.0, 1.2, 0.8)
    text(b, 'SD', 25.0, 69.0, 0.8)                  # SD-Karte des DFPlayers wird hier eingeschoben
    text(b, 'DISPLAY-AUGEN', 25.0, 26.9, 1.3, dicke=0.2)          # unter der Betriebs-LED (Lichtleiter darüber)
    text(b, 'Träger v' + VERSION + ' · nicht-kommerziell', 25.0, 28.3, 0.8)
    text(b, 'PolyForm NC 1.0.0', 25.0, 29.5, 0.8)
    for i, t in enumerate(['Display-Augen v' + VERSION, 'PolyForm Noncommercial 1.0.0', '4 Lagen · SMD bei JLCPCB']):
        text(b, t, 25.0, 25.0 + 1.5 * i, 0.8, layer=pcbnew.B_SilkS)

    # Sperrflächen um die Befestigungslöcher: oben Schraubenkopf M3 (Ø 5,5 mm), unten Ruthex-Einpresshülse im Druckteil
    for x, y in [(LOCH, LOCH), (BREITE - LOCH, LOCH), (LOCH, HOEHE - LOCH), (BREITE - LOCH, HOEHE - LOCH)]:
        z = pcbnew.ZONE(b)
        z.SetIsRuleArea(True)
        z.SetLayerSet(pcbnew.LSET.AllCuMask())
        z.SetDoNotAllowTracks(True)
        z.SetDoNotAllowVias(True)
        z.SetDoNotAllowCopperPour(True)
        z.SetDoNotAllowPads(False)
        z.SetDoNotAllowFootprints(False)
        z.SetZoneName('Schraube M3')
        for i in range(24):
            a = 2 * math.pi * i / 24
            z.AppendCorner(P(x + SPERR_R * math.cos(a), y + SPERR_R * math.sin(a)), -1)
        b.Add(z)

    pcbnew.SaveBoard(ziel, b)
    print(ziel)


if __name__ == '__main__':
    main()
