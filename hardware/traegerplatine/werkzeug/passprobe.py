# Passprobe der Trägerplatine v2.1 als Druckteil: Platine 1:1 mit den Hüllen aller hohen Bauteile und Module,
# damit Gehäuse, Befestigung, Lichtleiter und Öffnungen vor dem Eintreffen der echten Platine geprüft werden können.
#
# Lage wie in bauteile.py (Ursprung links oben, Y nach unten); im Modell zeigt +Y zur Oberkante (USB-C des XIAO),
# Z = 0 ist die Unterseite der Platine. Gedruckt wird mit der Unterseite auf dem Bett, ohne Stützen.
#
# Hüllmaße der Stecker und Buchsenleisten: gemessen am 2026-12-30 an den 3D-Modellen (EasyEDA/LCSC) über
# kicad-cli pcb export stl, je Bauteil Gehäuse (über 2 mm Höhe) und Füße/Lötfahnen (unter 1,2 mm Höhe).
# Module: XIAO und DFPlayer stecken mit Stiftleiste (Kunststoff 2,5 mm) auf den Buchsen; der Raum unter ihnen wird
# voll gefüllt (dort liegen nur die Bauteile unter dem Modul, für das Gehäuse ohne Bedeutung).
#
# Aufruf (Python mit numpy, trimesh, manifold3d):  python3 werkzeug/passprobe.py [ziel ohne Endung]
# Schreibt <ziel>.stl und <ziel>.3mf (Druckprojekt Creality Print V8, K2 Plus 0,4 mm, CR-PETG, siehe creality_3mf.py).
import sys

import numpy as np
import trimesh

from bauteile import BREITE, HOEHE, LOCH, DFP_X, DFP_Y, XIAO_X, XIAO_Y, VERSION

DICKE = 1.6             # Platine
ECKE = 2.0              # Eckradius (wie platine.py)
BOHRUNG = 3.2           # M3
STIFT_KUNSTSTOFF = 2.5  # Kunststoffsteg der Stiftleiste unter XIAO und DFPlayer

# Buchsenleisten, Nennhöhe laut Teilenummer
BUCHSE_XIAO = 8.5
BUCHSE_DFP = 5.0

# XIAO ESP32-S3: 21 × 17,8 mm (Seeed), Platine 1,2 mm, höchstes Teil USB-C 3,2 mm; USB-C steht 1,5 mm über die Kante
XIAO_PLATINE = 1.2
XIAO_TEILE = 3.4
XIAO_USB = (9.0, 1.5, 3.2)          # Breite, Überstand, Höhe
# DFPlayer Mini: 20,32 × 20,32 mm (DFRobot), Platine 1,2 mm, Teile (SD-Halter) bis 2,3 mm
DFP_PLATINE = 1.2
DFP_TEILE = 2.3
DFP_KANTE = 20.32

# Gehäuse (x0, x1, y0, y1, Höhe) und Füße (x0, x1, y0, y1, Höhe), Platinenkoordinaten, Höhe ab Oberseite
STECKER = {
    'J1': ((2.60, 8.60, 19.48, 44.44, 8.09), (3.41, 10.80, 19.48, 44.44, 1.05)),
    'J2': ((41.40, 47.40, 19.77, 44.72, 8.09), (39.20, 46.59, 19.77, 44.72, 1.05)),
    'J3': ((41.20, 47.20, 49.20, 59.20, 8.09), (38.20, 46.39, 49.20, 59.20, 1.19)),
    'J4': ((25.73, 38.19, 41.00, 47.00, 8.09), (25.73, 38.19, 38.80, 46.19, 1.17)),
    'J5': ((3.00, 9.00, 8.20, 18.20, 8.09), (3.81, 12.00, 8.20, 18.20, 1.19)),
    'J6': ((11.73, 24.19, 41.00, 47.00, 8.09), (11.73, 24.19, 38.80, 46.19, 1.17)),
    'J7': ((41.00, 47.00, 8.20, 18.20, 8.09), (38.00, 46.19, 8.20, 18.20, 1.19)),
    'J8': ((2.80, 8.80, 49.20, 59.20, 8.09), (3.61, 11.80, 49.20, 59.20, 1.19)),
    'J9': ((16.13, 18.63, 1.98, 20.26, BUCHSE_XIAO), (15.03, 19.73, 1.98, 20.26, 1.18)),
    'J10': ((31.37, 33.87, 1.98, 20.26, BUCHSE_XIAO), (30.27, 34.97, 1.98, 20.26, 1.18)),
    'J11': ((14.73, 17.23, 49.23, 70.00, BUCHSE_DFP), (13.53, 18.44, 49.23, 70.00, 1.09)),
    'J12': ((32.76, 35.26, 49.23, 70.00, BUCHSE_DFP), (31.56, 36.47, 49.23, 70.00, 1.09)),
}
# Kleine Teile, die für das Gehäuse zählen: Schiebeschalter SW1 (PCM12, Gehäuse 6,7 × 2,6 × 1,4) und LED D2
# (0603, Lage für den Lichtleiter Ø 3 mm)
KLEIN = {
    'SW1': (31.6 - 3.35, 31.6 + 3.35, 33.6 - 1.3, 33.6 + 1.3, 1.4),
    'D2': (22.6 - 0.8, 22.6 + 0.8, 24.9 - 0.4, 24.9 + 0.4, 0.8),
}


def quader(x0, x1, y0, y1, z0, z1):
    """Quader aus Platinenkoordinaten (Y nach unten) in Modellkoordinaten (Y nach oben)."""
    b = trimesh.creation.box(extents=(x1 - x0, y1 - y0, z1 - z0))
    b.apply_translation(((x0 + x1) / 2, HOEHE - (y0 + y1) / 2, (z0 + z1) / 2))
    return b


def platte():
    r = ECKE
    teile = [quader(r, BREITE - r, 0, HOEHE, 0, DICKE), quader(0, BREITE, r, HOEHE - r, 0, DICKE)]
    for x, y in ((r, r), (BREITE - r, r), (r, HOEHE - r), (BREITE - r, HOEHE - r)):
        z = trimesh.creation.cylinder(radius=r, height=DICKE, sections=64)
        z.apply_translation((x, HOEHE - y, DICKE / 2))
        teile.append(z)
    p = trimesh.boolean.union(teile, engine='manifold')
    loecher = []
    for x, y in ((LOCH, LOCH), (BREITE - LOCH, LOCH), (LOCH, HOEHE - LOCH), (BREITE - LOCH, HOEHE - LOCH)):
        z = trimesh.creation.cylinder(radius=BOHRUNG / 2, height=DICKE + 2, sections=64)
        z.apply_translation((x, HOEHE - y, DICKE / 2))
        loecher.append(z)
    return trimesh.boolean.difference([p] + loecher, engine='manifold')


def modell():
    o = DICKE                                   # Oberseite der Platine
    teile = [platte()]
    for gehaeuse, fuss in STECKER.values():
        for x0, x1, y0, y1, h in (gehaeuse, fuss):
            teile.append(quader(x0, x1, y0, y1, o - 0.01, o + h))
    for x0, x1, y0, y1, h in KLEIN.values():
        teile.append(quader(x0, x1, y0, y1, o - 0.01, o + h))

    # XIAO: Umriss wie DA_XIAO_ESP32S3_Umriss (Drehung 90°, USB zur Oberkante)
    z_xiao = o + BUCHSE_XIAO + STIFT_KUNSTSTOFF
    x0, x1 = XIAO_X - 8.9, XIAO_X + 8.9
    y0, y1 = XIAO_Y - 10.55, XIAO_Y + 10.425
    teile.append(quader(x0, x1, y0, y1, o - 0.01, z_xiao + XIAO_PLATINE + XIAO_TEILE))
    b, ue, h = XIAO_USB
    teile.append(quader(XIAO_X - b / 2, XIAO_X + b / 2, y0 - ue, y0 + 1.0, z_xiao + XIAO_PLATINE,
                        z_xiao + XIAO_PLATINE + h))

    # DFPlayer: Mitte des Pinrasters, SD-Schlitz zur Unterkante
    z_dfp = o + BUCHSE_DFP + STIFT_KUNSTSTOFF
    k = DFP_KANTE / 2
    teile.append(quader(DFP_X - k, DFP_X + k, DFP_Y - k, DFP_Y + k, o - 0.01, z_dfp + DFP_PLATINE + DFP_TEILE))

    m = trimesh.boolean.union(teile, engine='manifold')
    m.metadata['name'] = 'Passprobe Traegerplatine v%s' % VERSION
    return m


# Filament: Creality CR-PETG (Systemprofil von Creality Print V8)
FILAMENT = 'CR-PETG @Creality K2 Plus 0.4 nozzle'

# Druckeinstellungen: maßhaltig, schnell, ohne Stützen (Platine liegt flach, Module voll gefüllt)
EINSTELLUNGEN = {
    'wall_loops': '3',
    'sparse_infill_density': '15%',
    'sparse_infill_pattern': 'grid',
    'top_shell_layers': '4',
    'bottom_shell_layers': '4',
    'enable_support': '0',
    'seam_position': 'aligned',
}


if __name__ == '__main__':
    import creality_3mf
    creality_3mf.FILAMENT = FILAMENT
    ziel = sys.argv[1] if len(sys.argv) > 1 else 'passprobe'
    m = modell()
    assert m.is_watertight and m.is_volume, 'Netz nicht geschlossen'
    m.export(ziel + '.stl')
    name = 'Passprobe Traegerplatine v%s' % VERSION
    creality_3mf.write(ziel + '.3mf', [(m.vertices, m.faces, name, 'normal_part')], name, EINSTELLUNGEN, {})
    lo, hi = m.bounds
    print('%s.stl/.3mf: %d Dreiecke, %.1f × %.1f × %.1f mm' % (ziel, len(m.faces), *(hi - lo)))
