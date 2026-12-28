#!/usr/bin/env python3
# Eigene SMD-Footprints der Trägerplatine (bibliothek/da_traeger.pretty), Maße nach den Datenblättern bzw. den
# Landepads im JLCPCB/LCSC-Katalog. Ursprung und Ausrichtung wie dort, damit die Bestückungsdrehung bei JLCPCB passt.
#  - XH-Stecker stehend SMD, Raster 2,54 mm (BOOMELE „XH-nP Vertical welding“, C146125/C146126/C146131):
#    Signalpads 1,3 x 4,5 auf y = +2,68, Haltepads 1,8 x 3,9 auf y = -2,68, Pin 1 links
#  - Buchsenleiste 1x7 SMD 8,5 mm (hanxia HX PM2.54-1x7P TP H8.5-YQ, C46635843) für den XIAO:
#    Pads 1,02 x 3,0 wechselseitig ±1,5 mm, Pin 1 auf +1,5
#  - Buchsenleiste 1x8 SMD 5,0 mm (SHOU HAN PM2.54-1x8PLT-H5.0-R, C55218892) für den DFPlayer Mini:
#    Pads 1,27 x 2,2 wechselseitig ±1,8 mm, Pin 1 auf -1,8
# 3D-Modelle (EasyEDA, ohne Lizenzangabe) holt werkzeug/hole_easyeda.sh nach 3d/, sie kommen nicht ins Repo.
import os
import uuid

HIER = os.path.dirname(os.path.abspath(__file__))
ZIEL = os.path.join(os.path.dirname(HIER), 'bibliothek', 'da_traeger.pretty')


def u(*t):
    return str(uuid.uuid5(uuid.NAMESPACE_URL, 'da_traeger/fp/' + '/'.join(map(str, t))))


def f(v):
    return ('%.4f' % v).rstrip('0').rstrip('.')


def rechteck(name, x0, y0, x1, y1, layer, breite):
    return ''.join('  (fp_line (start %s %s) (end %s %s) (stroke (width %s) (type solid)) (layer "%s") (uuid "%s"))\n'
                   % (f(a), f(b), f(c), f(d), f(breite), layer, u(name, layer, i))
                   for i, (a, b, c, d) in enumerate([(x0, y0, x1, y0), (x1, y0, x1, y1), (x1, y1, x0, y1), (x0, y1, x0, y0)]))


def silk_geklippt(name, rechteck_mm, pads, abstand=0.25):
    """Umriss im Bestückungsdruck, an den Pads (plus Abstand) unterbrochen."""
    x0, y0, x1, y1 = rechteck_mm
    teile = []
    for (a, b, c, d) in [(x0, y0, x1, y0), (x1, y0, x1, y1), (x1, y1, x0, y1), (x0, y1, x0, y0)]:
        waag = b == d
        lo, hi = sorted((a, c)) if waag else sorted((b, d))
        fest = b if waag else a
        frei = [(lo, hi)]
        for _, px, py, pb, ph in pads:
            qx0, qx1, qy0, qy1 = px - pb / 2 - abstand, px + pb / 2 + abstand, py - ph / 2 - abstand, py + ph / 2 + abstand
            if waag and qy0 < fest < qy1:
                schnitt = (qx0, qx1)
            elif not waag and qx0 < fest < qx1:
                schnitt = (qy0, qy1)
            else:
                continue
            neu = []
            for s0, s1 in frei:
                if schnitt[1] <= s0 or schnitt[0] >= s1:
                    neu.append((s0, s1))
                    continue
                if schnitt[0] > s0:
                    neu.append((s0, schnitt[0]))
                if schnitt[1] < s1:
                    neu.append((schnitt[1], s1))
            frei = neu
        for s0, s1 in frei:
            if s1 - s0 > 0.2:
                teile.append((s0, fest, s1, fest) if waag else (fest, s0, fest, s1))
    return ''.join('  (fp_line (start %s %s) (end %s %s) (stroke (width 0.15) (type solid)) (layer "F.SilkS") (uuid "%s"))\n'
                   % (f(a), f(b), f(c), f(d), u(name, 'silkg', i)) for i, (a, b, c, d) in enumerate(teile))


def footprint(name, beschreibung, pads, koerper, hof, modell, lcsc, drehung_modell=0, versatz_modell=0):
    """pads: [(Nummer, x, y, b, h)], koerper/hof: (x0, y0, x1, y1)."""
    s = '(footprint "%s"\n  (version 20241229)\n  (generator "da_traeger")\n  (generator_version "9.0")\n  (layer "F.Cu")\n' % name
    s += '  (descr "%s")\n  (attr smd)\n' % beschreibung
    for feld, wert, y, lay, hide in [('Reference', 'REF**', hof[1] - 1.2, 'F.SilkS', False), ('Value', name, hof[3] + 1.2, 'F.Fab', False),
                                     ('Datasheet', '', 0, 'F.Fab', True), ('Description', beschreibung, 0, 'F.Fab', True),
                                     ('LCSC', lcsc, 0, 'F.Fab', True)]:
        s += '  (property "%s" "%s" (at 0 %s 0) (layer "%s")%s (uuid "%s") (effects (font (size 1 1) (thickness 0.15))))\n' % (
            feld, wert, f(y), lay, ' (hide yes)' if hide else '', u(name, feld))
    s += silk_geklippt(name, koerper, pads)
    s += rechteck(name, *koerper, 'F.Fab', 0.1)
    s += rechteck(name, *hof, 'F.CrtYd', 0.05)
    for nr, x, y, b, h in pads:
        s += '  (pad "%s" smd rect (at %s %s) (size %s %s) (layers "F.Cu" "F.Paste" "F.Mask") (uuid "%s"))\n' % (
            nr, f(x), f(y), f(b), f(h), u(name, 'pad', nr, x, y))
    s += '  (model "${KIPRJMOD}/3d/%s.step" (offset (xyz %s 0 0)) (scale (xyz 1 1 1)) (rotate (xyz 0 0 %s)))\n' % (
        modell, f(versatz_modell), drehung_modell)
    s += '  (embedded_fonts no)\n)\n'
    open(os.path.join(ZIEL, name + '.kicad_mod'), 'w', encoding='utf-8').write(s)
    return name


def xh(n, lcsc, modell):
    a = (n - 1) / 2 * 2.54
    pads = [(str(i + 1), -a + 2.54 * i, 2.68, 1.3, 4.5) for i in range(n)]
    pads += [('', -a - 3.2, -2.68, 1.8, 3.9), ('', a + 3.2, -2.68, 1.8, 3.9)]   # Haltepads ohne Netz
    k = a + 3.81
    return footprint('DA_XH_SMD_1x%02d_P2.54_Vertical' % n,
                     'Stecker XH stehend SMD, %d-polig, Raster 2,54 mm (BOOMELE XH-%dP Vertical welding, LCSC %s)' % (n, n, lcsc),
                     pads, (-k, -4.93, k, 1.13), (-(a + 4.35), -5.2, a + 4.35, 5.2), modell, lcsc,
                     versatz_modell=a if 'XH2.50' in modell else 0)   # diese Modelle haben den Ursprung an Pin 1


def buchse(n, versatz, pb, ph, hoehe, lcsc, modell, drehung_modell, erster):
    a = (n - 1) / 2 * 2.54
    pads = [(str(i + 1), -a + 2.54 * i, erster * versatz * (1 if i % 2 == 0 else -1), pb, ph) for i in range(n)]
    k = n * 2.54 / 2
    y = versatz + ph / 2 + 0.25
    return footprint('DA_Buchse_SMD_1x%02d_P2.54_H%s' % (n, hoehe),
                     'Buchsenleiste 1x%d SMD, Raster 2,54 mm, %s mm hoch, Pads wechselseitig (LCSC %s)' % (n, hoehe, lcsc),
                     pads, (-k, -1.27, k, 1.27), (-k - 0.25, -y, k + 0.25, y), modell, lcsc, drehung_modell)




def umriss(name, beschreibung, rechteck_mm, linien, modell):
    """Nur Platine (kein Schaltplansymbol, keine Bestückung): Umriss eines aufgesteckten Moduls, optional mit 3D-Modell."""
    x0, y0, x1, y1 = rechteck_mm
    s = '(footprint "%s"\n  (version 20241229)\n  (generator "da_traeger")\n  (generator_version "9.0")\n  (layer "F.Cu")\n' % name
    s += '  (descr "%s")\n  (attr board_only exclude_from_pos_files exclude_from_bom)\n' % beschreibung
    for feld, wert, y, lay in [('Reference', 'REF**', y0 - 1, 'F.Fab'), ('Value', name, y1 + 1, 'F.Fab')]:
        s += '  (property "%s" "%s" (at 0 %s 0) (layer "%s") (hide yes) (uuid "%s") (effects (font (size 1 1) (thickness 0.15))))\n' % (
            feld, wert, f(y), lay, u(name, feld))
    for i, (a, b, c, d) in enumerate(linien):
        s += '  (fp_line (start %s %s) (end %s %s) (stroke (width 0.1) (type solid)) (layer "F.Fab") (uuid "%s"))\n' % (
            f(a), f(b), f(c), f(d), u(name, 'silk', i))   # nur Fab: die Buchsenleisten tragen den Druck
    if modell:
        (ox, oy, oz), (rx, ry, rz), datei = modell
        s += '  (model "${KIPRJMOD}/3d/%s" (offset (xyz %s %s %s)) (scale (xyz 1 1 1)) (rotate (xyz %s %s %s)))\n' % (
            datei, f(ox), f(oy), f(oz), rx, ry, rz)
    s += '  (embedded_fonts no)\n)\n'
    open(os.path.join(ZIEL, name + '.kicad_mod'), 'w', encoding='utf-8').write(s)
    return name


def main():
    os.makedirs(ZIEL, exist_ok=True)
    namen = [xh(2, 'C146125', 'CONN-SMD_XH2.54-LS-2P'), xh(3, 'C146126', 'CONN-SMD_XH2.50-LS-3P'),
             xh(8, 'C146131', 'CONN-SMD_XH2.50-LS-8P'),
             buchse(7, 1.5, 1.02, 3.0, '8.5', 'C46635843', 'HDR-SMD_7P-P2.54-V-F-LS4.7-A', 180, 1),
             buchse(8, 1.8, 1.27, 2.2, '5.0', 'C55218892', 'HDR-SMD_8P-P2.54-V-F-LS4.9', 0, -1),
             # XIAO: Ursprung = Mitte des Pinrasters, USB zeigt nach +X (wie der Seeed-Footprint), Modell 8,5 mm hoch auf den Buchsen
             umriss('DA_XIAO_ESP32S3_Umriss', 'Umriss Seeed XIAO ESP32-S3 auf 2x Buchsenleiste 1x7 (Reihen 15,24 mm)',
                    (-10.425, -8.9, 10.55, 8.9),
                    [(-10.425, -8.9, 10.55, -8.9), (10.55, -8.9, 10.55, 8.9), (10.55, 8.9, -10.425, 8.9), (-10.425, 8.9, -10.425, -8.9),
                     (10.55, -4.5, 12.05, -4.5), (12.05, -4.5, 12.05, 4.5), (12.05, 4.5, 10.55, 4.5)],
                    ((-1.778, -6.1722, 8.5), (-90, 0, 0), 'XIAO-ESP32S3 v2.step')),
             # DFPlayer Mini: 20,32 x 20,32 mm, Pinreihen 18,03 mm (DFRobot DFR0299, Maßzeichnung v1.1), SD-Karte von +Y
             umriss('DA_DFPlayer_Mini_Umriss', 'Umriss DFPlayer Mini (20,32 x 20,32 mm) auf 2x Buchsenleiste 1x8, SD-Karte zur Kante',
                    (-10.16, -10.16, 10.16, 10.16),
                    [(-10.16, -10.16, -1.5, -10.16), (1.5, -10.16, 10.16, -10.16), (10.16, -10.16, 10.16, 10.16),
                     (10.16, 10.16, -10.16, 10.16), (-10.16, 10.16, -10.16, -10.16),
                     (-1.5, -10.16, 0, -8.9), (0, -8.9, 1.5, -10.16)], None)]
    for n in namen:
        print(os.path.join(ZIEL, n + '.kicad_mod'))


if __name__ == '__main__':
    main()
