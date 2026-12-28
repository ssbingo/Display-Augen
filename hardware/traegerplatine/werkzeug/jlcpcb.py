#!/usr/bin/env python3
# Stückliste (BOM) und Bestückungsliste (CPL) im JLCPCB-Format für die SMD-Bauteile.
# Aufruf: python3 jlcpcb.py <kicad-pos.csv> <Zielordner>
import csv
import os
import sys

from bauteile import BAUTEILE, LCSC

# JLCPCB dreht manche Bauformen anders als KiCad. Nach dem Hochladen in der Bestückungsvorschau prüfen
# (Kathodenstrich von D1 und D2 zur Markierung im Bestückungsdruck).
DREHUNG_KORREKTUR = {}


def main():
    pos, ziel = sys.argv[1], sys.argv[2]
    os.makedirs(ziel, exist_ok=True)
    teile = {ref: (wert, fp.split(':')[1]) for ref, _, wert, fp, *_ in BAUTEILE if ref in LCSC}
    ordnung = lambda r: (r.rstrip('0123456789'), int(r[len(r.rstrip('0123456789')):]))
    gruppen, werte = {}, {}
    for ref, (wert, fp) in sorted(teile.items()):              # gleiche LCSC-Nummer = eine Zeile (Stecker heißen je Platz anders)
        werte.setdefault((fp, LCSC[ref]), set()).add(wert)
    for ref, (wert, fp) in sorted(teile.items()):
        k = (fp, LCSC[ref])
        gruppen.setdefault((wert if len(werte[k]) == 1 else fp.replace('DA_', '').replace('_', ' '), fp, LCSC[ref]), []).append(ref)
    with open(os.path.join(ziel, 'da_traeger_bom_jlcpcb.csv'), 'w', newline='', encoding='utf-8') as f:
        w = csv.writer(f)
        w.writerow(['Comment', 'Designator', 'Footprint', 'LCSC Part #'])
        for (wert, fp, lcsc), refs in sorted(gruppen.items(), key=lambda g: ordnung(min(g[1], key=ordnung))):
            w.writerow([wert, ','.join(sorted(refs, key=ordnung)), fp, lcsc])
    with open(pos, encoding='utf-8') as f, open(os.path.join(ziel, 'da_traeger_cpl_jlcpcb.csv'), 'w', newline='', encoding='utf-8') as g:
        w = csv.writer(g)
        w.writerow(['Designator', 'Mid X', 'Mid Y', 'Layer', 'Rotation'])
        gefunden = set()
        for z in csv.DictReader(f):
            ref = z['Ref']
            if ref not in LCSC:
                continue
            gefunden.add(ref)
            rot = (float(z['Rot']) + DREHUNG_KORREKTUR.get(teile[ref][1], 0)) % 360
            w.writerow([ref, '%.4fmm' % float(z['PosX']), '%.4fmm' % float(z['PosY']),
                        'Top' if z['Side'] == 'top' else 'Bottom', '%g' % rot])
    fehlt = set(LCSC) - gefunden
    assert not fehlt, 'nicht in der Positionsdatei: %s' % fehlt
    print('BOM/CPL:', len(teile), 'Bauteile')


if __name__ == '__main__':
    main()
