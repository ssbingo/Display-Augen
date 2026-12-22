#!/usr/bin/env python3
# Erzeugt da_traeger.kicad_pcb: Umriss 50 x 50 mm, Bauteile mit Netzen aus bauteile.py, Beschriftung.
# Die Leiterbahnen kommen danach aus routen.py (Freerouting), die Masseflächen ebenfalls dort.
import math
import os

import pcbnew

from bauteile import BAUTEILE, BREITE, HOEHE, LOCH, PROJEKT, uid

HIER = os.path.dirname(os.path.abspath(__file__))
PROJ = os.path.dirname(HIER)
FPLIB = '/usr/share/kicad/footprints'
X0 = Y0 = 100.0          # Lage der Platine im KiCad-Blatt
ECKE = 2.0               # Eckradius
SPERR_R = 3.2            # Radius der kupferfreien Zone um die M3-Löcher


def P(x, y):
    return pcbnew.VECTOR2I(pcbnew.FromMM(X0 + x), pcbnew.FromMM(Y0 + y))


def bib_pfad(lib):
    if lib == 'Seeed_Studio_XIAO_Series':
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


PINNAMEN = {'U1': {'8': 'D7/RX/GPIO44'}}
REF_LAGE = {'R1': (14.5, 38.0, 0), 'R2': (9.5, 14.6, 0), 'R3': (11.5, 14.6, 0), 'C2': (13.5, 14.6, 0),
            'D1': (38.6, 7.2, 0), 'C1': (35.1, 13.2, 90), 'D2': (37.6, 18.0, 0), 'R4': (40.9, 18.0, 0),
            'C3': (20.5, 36.9, 0), 'C4': (23.0, 36.9, 0), 'SW1': (37.6, 36.6, 0)}


def main():
    ziel = os.path.join(PROJ, PROJEKT + '.kicad_pcb')
    b = pcbnew.NewBoard(ziel)
    netze = {}

    def netz(name):
        if not name.startswith('+') and name != 'GND':
            name = '/' + name                      # lokale Labels im Schaltplan heißen /NAME
        if name not in netze:
            ni = pcbnew.NETINFO_ITEM(b, name)
            b.Add(ni)
            netze[name] = ni
        return netze[name]

    for ref, _, wert, fp_id, pinnetze, _, (x, y, w), beschr in BAUTEILE:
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
                if n is None:                      # offener Pin: KiCad-Name wie im Schaltplan
                    n = 'unconnected-(%s-%s-Pad%s)' % (ref, PINNAMEN[ref][nr].replace('/', '{slash}'), nr)
                    netze[n] = netze.get(n) or pcbnew.NETINFO_ITEM(b, n)
                    b.Add(netze[n])
                    pad.SetNet(netze[n])
                else:
                    pad.SetNet(netz(n))
                    if n == 'GND' and ref in ('J1', 'J2', 'D2'):   # Display-Masse und LED voll an die Fläche (sonst Insel bzw. nur eine Speiche)
                        pad.SetLocalZoneConnection(pcbnew.ZONE_CONNECTION_FULL)
        rf = fp.Reference()
        rf.SetTextSize(pcbnew.VECTOR2I(pcbnew.FromMM(0.9), pcbnew.FromMM(0.9)))
        rf.SetTextThickness(pcbnew.FromMM(0.14))
        if ref in REF_LAGE:                        # Referenz gezielt neben das Bauteil
            rx, ry, rw = REF_LAGE[ref]
            rf.SetPosition(P(rx, ry))
            rf.SetTextAngleDegrees(rw)
        else:                                      # Stecker tragen Klartext, Löcher und XIAO brauchen keine Referenz
            rf.SetVisible(False)
    umriss(b)

    # Beschriftung der Stecker (Pinnamen wie auf den GC9A01-Modulen)
    namen = ['VCC', 'GND', 'SCL', 'SDA', 'DC', 'CS', 'RST', 'BLK']
    for i, n in enumerate(namen):
        text(b, n, 8.0, 21.9 + 2.5 * i, 0.8, links=True)
        text(b, n, 42.0, 21.9 + 2.5 * i, 0.8, rechts=True)
    text(b, 'DISPLAY L', 11.7, 30.65, 1.0, winkel=90)
    text(b, 'DISPLAY R', 38.3, 30.65, 1.0, winkel=-90)
    for t, x in [('NASE', 14.5), ('PIR', 26.8), ('5V IN', 37.25)]:
        text(b, t, x, 41.9, 0.9)
    text(b, '3V3', 27.4, 38.4, 0.8, rechts=True)   # SW1: Versorgung des PIR-Steckers wählen
    text(b, '5V', 36.6, 38.4, 0.8, links=True)
    text(b, 'AKKU', 4.4, 17.7, 0.9)
    text(b, 'XIAO BAT', 15.3, 4.75, 0.8, winkel=90)
    # Pinnamen der kleinen Stecker auf der Rückseite (vorne ist dort kein Platz)
    unten = [('+5V', 12.0, 47.9), ('DIN', 14.5, 47.9), ('GND', 17.0, 47.9), ('VCC', 24.3, 47.9), ('OUT', 26.8, 47.9),
             ('GND', 29.3, 47.9), ('5V', 36.0, 47.9), ('GND', 38.5, 47.9), ('+', 6.3, 11.0), ('-', 6.3, 13.5),
             ('+', 13.4, 3.5), ('-', 13.4, 6.0)]
    for t, x, y in unten:
        text(b, t, x, y, 0.8, layer=pcbnew.B_SilkS)
    for i, n in enumerate(namen):
        text(b, n, 7.4, 21.9 + 2.5 * i, 0.8, layer=pcbnew.B_SilkS, rechts=True)   # gespiegelt: rechtsbündig läuft nach rechts
        text(b, n, 42.6, 21.9 + 2.5 * i, 0.8, layer=pcbnew.B_SilkS, links=True)
    text(b, 'USB-C', 25.0, 1.2, 0.8)
    text(b, 'DISPLAY-AUGEN', 25.0, 30.5, 1.4, dicke=0.2)
    text(b, 'XIAO ESP32-S3 Träger v1.0', 25.0, 32.6, 0.9)
    text(b, 'nicht-kommerziell · PolyForm NC 1.0.0', 25.0, 34.4, 0.8)
    for i, t in enumerate(['Display-Augen v1.0', 'PolyForm Noncommercial 1.0.0', 'XIAO-FP: Seeed, CC BY-SA 4.0']):
        text(b, t, 25.0, 29.9 + 1.5 * i, 0.8, layer=pcbnew.B_SilkS)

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
