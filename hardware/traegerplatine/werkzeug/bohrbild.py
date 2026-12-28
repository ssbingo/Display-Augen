#!/usr/bin/env python3
# Bemaßte Zeichnung der Befestigungslöcher (doku/befestigung.svg). Maße werden aus da_traeger.kicad_pcb gelesen,
# damit die Zeichnung immer zur Fertigung passt. Die SVG ist im Maßstab 1:1 (Einheit mm); PNG und PDF erzeugt bauen.sh.
import os
import sys

import pcbnew

HIER = os.path.dirname(os.path.abspath(__file__))
PROJ = os.path.dirname(HIER)
sys.path.insert(0, HIER)
from platine import ECKE  # noqa: E402
from bauteile import VERSION  # noqa: E402

OX, OY = 32.0, 34.0           # Lage der linken oberen Platinenecke auf dem Blatt
BLATT_B, BLATT_H = 125.0, 170.0
SCHRIFT = 2.4
LINIE = 0.25
DUENN = 0.13


def mm(v):
    return ('%.1f' % v).replace('.', ',')


def lesen():
    b = pcbnew.LoadBoard(os.path.join(PROJ, 'da_traeger.kicad_pcb'))
    r = b.GetBoardEdgesBoundingBox()
    lw = 0.1                                                     # Linienbreite der Kontur abziehen
    x0, y0 = pcbnew.ToMM(r.GetX()) + lw / 2, pcbnew.ToMM(r.GetY()) + lw / 2
    w, h = pcbnew.ToMM(r.GetWidth()) - lw, pcbnew.ToMM(r.GetHeight()) - lw
    loecher = []
    for f in sorted(b.GetFootprints(), key=lambda f: f.GetReference()):
        if f.GetReference().startswith('H'):
            p = list(f.Pads())[0]
            loecher.append((f.GetReference(), round(pcbnew.ToMM(p.GetPosition().x) - x0, 3),
                            round(pcbnew.ToMM(p.GetPosition().y) - y0, 3), pcbnew.ToMM(p.GetDrillSize().x)))
    sperr = None
    for z in b.Zones():
        if z.GetIsRuleArea():
            bb = z.GetBoundingBox()
            sperr = round(pcbnew.ToMM(bb.GetWidth()), 1)
            break
    return round(w, 3), round(h, 3), loecher, sperr


class Svg:
    def __init__(self):
        self.t = []

    def add(self, s):
        self.t.append(s)

    def linie(self, x1, y1, x2, y2, w=DUENN, extra=''):
        self.add('<line x1="%.3f" y1="%.3f" x2="%.3f" y2="%.3f" stroke-width="%.3f" %s/>' % (x1, y1, x2, y2, w, extra))

    def text(self, x, y, s, anker='middle', groesse=SCHRIFT, drehen=0, fett=False):
        tr = ' transform="rotate(%d %.3f %.3f)"' % (drehen, x, y) if drehen else ''
        self.add('<text x="%.3f" y="%.3f" stroke="none" font-size="%.2f" text-anchor="%s"%s%s>%s</text>'
                 % (x, y, groesse, anker, ' font-weight="bold"' if fett else '', tr, s))

    def mass_h(self, x1, x2, y_teil, y_mass, wert):
        """Waagerechte Maßlinie zwischen x1 und x2 auf Höhe y_mass, Hilfslinien von y_teil."""
        s = 1 if y_mass > y_teil else -1
        self.linie(x1, y_teil + s * 0.8, x1, y_mass + s * 1.2)
        self.linie(x2, y_teil + s * 0.8, x2, y_mass + s * 1.2)
        self.linie(x1, y_mass, x2, y_mass, extra='marker-start="url(#p)" marker-end="url(#p)"')
        self.text((x1 + x2) / 2, y_mass - 1.3, wert)

    def mass_v(self, y1, y2, x_teil, x_mass, wert):
        s = 1 if x_mass > x_teil else -1
        self.linie(x_teil + s * 0.8, y1, x_mass + s * 1.2, y1)
        self.linie(x_teil + s * 0.8, y2, x_mass + s * 1.2, y2)
        self.linie(x_mass, y1, x_mass, y2, extra='marker-start="url(#p)" marker-end="url(#p)"')
        self.text(x_mass - 1.3, (y1 + y2) / 2, wert, drehen=-90)


def main():
    w, h, loecher, sperr = lesen()
    d = loecher[0][3]
    s = Svg()
    s.add('<?xml version="1.0" encoding="UTF-8"?>')
    s.add('<svg xmlns="http://www.w3.org/2000/svg" width="%gmm" height="%gmm" viewBox="0 0 %g %g" '
          'font-family="DejaVu Sans, Arial, sans-serif">' % (BLATT_B, BLATT_H, BLATT_B, BLATT_H))
    s.add('<defs><marker id="p" viewBox="0 0 10 10" refX="10" refY="5" markerWidth="2.4" markerHeight="1.6" '
          'markerUnits="userSpaceOnUse" orient="auto-start-reverse"><path d="M0,0 L10,5 L0,10 z" fill="#000"/></marker></defs>')
    s.add('<rect width="100%" height="100%" fill="#fff"/>')
    s.add('<g stroke="#000" fill="none">')
    # Platinenkontur und Löcher
    s.add('<rect x="%.3f" y="%.3f" width="%.3f" height="%.3f" rx="%.3f" stroke-width="%.2f" fill="#eef5ee"/>'
          % (OX, OY, w, h, ECKE, LINIE * 1.6))
    for ref, x, y, dm in loecher:
        cx, cy = OX + x, OY + y
        if sperr:
            s.add('<circle cx="%.3f" cy="%.3f" r="%.3f" stroke-width="%.2f" stroke-dasharray="0.8 0.5" stroke="#777"/>'
                  % (cx, cy, sperr / 2, DUENN))
        s.add('<circle cx="%.3f" cy="%.3f" r="%.3f" stroke-width="%.2f" fill="#fff"/>' % (cx, cy, dm / 2, LINIE))
        s.linie(cx - 3.0, cy, cx + 3.0, cy, extra='stroke-dasharray="1.2 0.4 0.2 0.4"')       # Mittellinien
        s.linie(cx, cy - 3.0, cx, cy + 3.0, extra='stroke-dasharray="1.2 0.4 0.2 0.4"')
    s.add('</g><g stroke="#000" fill="#000">')
    h1 = [l for l in loecher if l[0] == 'H1'][0]
    h4 = [l for l in loecher if l[0] == 'H4'][0]
    ax, ay, bx, by = OX + h1[1], OY + h1[2], OX + h4[1], OY + h4[2]
    # Maße oben (von der linken Kante) und links (von der oberen Kante)
    s.mass_h(OX, ax, OY, OY - 6, mm(h1[1]))
    s.mass_h(ax, bx, ay - 3, OY - 6, mm(h4[1] - h1[1]))
    s.mass_h(bx, OX + w, OY, OY - 6, mm(w - h4[1]))
    s.mass_h(OX, OX + w, OY, OY - 13, mm(w))
    s.mass_v(OY, ay, OX, OX - 6, mm(h1[2]))
    s.mass_v(ay, by, ax - 3, OX - 6, mm(h4[2] - h1[2]))
    s.mass_v(by, OY + h, OX, OX - 6, mm(h - h4[2]))
    s.mass_v(OY, OY + h, OX, OX - 13, mm(h))
    # Hinweise mit Bezugslinie
    h2 = [l for l in loecher if l[0] == 'H2'][0]
    hx, hy = OX + h2[1], OY + h2[2]
    s.linie(hx + d / 2 * 0.71, hy - d / 2 * 0.71, hx + 8, hy - 9)
    s.linie(hx + 8, hy - 9, hx + 30, hy - 9)
    s.text(hx + 8.5, hy - 9.8, '4× Ø%s (M3, ohne Kupfer)' % mm(d), anker='start')
    if sperr:
        s.linie(bx + sperr / 2 * 0.71, by + sperr / 2 * 0.71, bx + 8, by + 8)
        s.linie(bx + 8, by + 8, bx + 30, by + 8)
        s.text(bx + 8.5, by + 7.2, 'Sperrfläche Ø%s' % mm(sperr), anker='start')
        s.text(bx + 8.5, by + 10.6, '(keine Leiterbahnen)', anker='start', groesse=2.0)
    s.linie(OX + w - ECKE * 0.29, OY + ECKE * 0.29, OX + w + 5, OY + 4)
    s.linie(OX + w + 5, OY + 4, OX + w + 14, OY + 4)
    s.text(OX + w + 5.5, OY + 3.2, 'R%s (4×)' % mm(ECKE), anker='start')
    for ref, x, y, dm in loecher:
        s.text(OX + x + (2.6 if x < w / 2 else -2.6), OY + y + (4.6 if y < h / 2 else -3.0), ref,
               anker='start' if x < w / 2 else 'end', groesse=2.0)
    s.text(OX + w / 2, OY + 6.5, 'Oberkante: USB-C des XIAO', groesse=2.0)
    s.text(OX + w / 2, OY + h / 2 - 1, 'Ansicht von oben', groesse=2.4, fett=True)
    s.text(OX + w / 2, OY + h / 2 + 2.6, '(Bestückungsseite)', groesse=2.0)
    # Koordinatentabelle
    ty = OY + h + 11
    s.text(OX - 13, ty, 'Lochmitten in mm (Ursprung: linke obere Ecke, Y nach unten)', anker='start', fett=True)
    sp = [OX - 13, OX + 5, OX + 22, OX + 40, OX + 60]
    kopf = ['Loch', 'X', 'Y', 'X ab Mitte', 'Y ab Mitte']
    for x, k in zip(sp, kopf):
        s.text(x, ty + 5, k, anker='start', fett=True)
    s.add('<line x1="%.3f" y1="%.3f" x2="%.3f" y2="%.3f" stroke="#000" stroke-width="%.2f"/>'
          % (sp[0], ty + 6.3, sp[-1] + 18, ty + 6.3, DUENN))
    for i, (ref, x, y, dm) in enumerate(loecher):
        z = ty + 10.5 + i * 4.2
        werte = [ref, mm(x), mm(y), ('%+.1f' % (x - w / 2)).replace('.', ','), ('%+.1f' % (y - h / 2)).replace('.', ',')]
        for xx, v in zip(sp, werte):
            s.text(xx, z, v, anker='start')
    ty2 = ty + 10.5 + len(loecher) * 4.2 + 3
    for i, t in enumerate(['Platine %s × %s mm, Dicke 1,6 mm. Alle Maße in mm, Toleranz der Fertigung etwa ±0,1 mm.'
                           % (mm(w), mm(h)),
                           'Befestigung: M3 × 10 in Ruthex-Einpresshülsen (Bohrung im Druckteil nach Ruthex-Angabe).',
                           'Maßstab 1:1 (A4 ohne Skalierung drucken). Display-Augen Trägerplatine v' + VERSION + ' · PolyForm NC 1.0.0']):
        s.text(OX - 13, ty2 + i * 4.0, t, anker='start', groesse=2.0)
    s.add('</g></svg>')
    ziel = os.path.join(PROJ, 'doku', 'befestigung.svg')
    open(ziel, 'w', encoding='utf-8').write('\n'.join(s.t) + '\n')
    print(ziel)


if __name__ == '__main__':
    main()
