#!/usr/bin/env python3
# Erzeugt den Schaltplan da_traeger.kicad_sch aus bauteile.py.
# Jeder Pin bekommt einen kurzen Draht mit Netzlabel (Versorgung: GND/+3V3/+5V-Symbol), dadurch keine kreuzenden Linien.
import os

from bauteile import BAUTEILE, BREITE, HOEHE, LCSC, NUR_SCHALTPLAN, PROJEKT, VERSION, uid
from sexpr import Q, kind, kinder, lesen, schreiben

HIER = os.path.dirname(os.path.abspath(__file__))
PROJ = os.path.dirname(HIER)
SYMLIB = '/usr/share/kicad/symbols'
VERSORGUNG = {'GND': 'power:GND', '+3V3': 'power:+3V3', '+5V': 'power:+5V'}
RASTER = 2.54


def bibliothek(lib):
    pfad = os.path.join(PROJ, 'bibliothek', 'da_traeger.kicad_sym') if lib == 'da_traeger' else os.path.join(SYMLIB, lib + '.kicad_sym')
    return {s[1]: s for s in kinder(lesen(open(pfad, encoding='utf-8').read()), 'symbol')}


_cache = {}


def lib_symbol(lib_id):
    lib, name = lib_id.split(':')
    if lib not in _cache:
        _cache[lib] = bibliothek(lib)
    s = _cache[lib][name]
    assert not kind(s, 'extends'), lib_id
    return s


def pins(lib_id):
    """{Nummer: (x, y, Winkel)} in Symbolkoordinaten (Y nach oben)."""
    erg = {}
    for einheit in kinder(lib_symbol(lib_id), 'symbol'):
        for p in kinder(einheit, 'pin'):
            at = kind(p, 'at')
            erg[str(kind(p, 'number')[1])] = (float(at[1]), float(at[2]), int(float(at[3])))
    return erg


def eingebettet(lib_id):
    s = [x for x in lib_symbol(lib_id)]
    s[1] = Q(lib_id)
    return s


def r(v):
    return round(v, 4)


def eff(groesse=1.27, verborgen=False, justify=None):
    e = ['effects', ['font', ['size', groesse, groesse]]]
    if justify:
        e.append(['justify', *justify])
    if verborgen:
        e.append(['hide', 'yes'])
    return e


def feldlage(lib_id, x, y):
    """Lage von Referenz und Wert: über/unter Bauteilen mit seitlichen Pins, rechts neben stehenden Bauteilen."""
    p = pins(lib_id)
    if not p:
        return (x, r(y - 3.81), None), (x, r(y + 3.81), None)
    if all(w in (90, 270) for _, _, w in p.values()):
        return (r(x + 2.54), r(y - 1.27), ['left']), (r(x + 2.54), r(y + 1.27), ['left'])
    ys = [y - py for _, py, _ in p.values()]
    rand = 3.81 if not lib_id.startswith('da_') else 5.08
    return (x, r(min(ys) - rand), None), (x, r(max(ys) + rand), None)


def symbol_instanz(lib_id, ref, wert, fp, x, y, schluessel, verborgen_ref=False, beschreibung='', drehung=0, felder=None):
    (rx, ry, rj), (vx, vy, vj) = felder or feldlage(lib_id, x, y)
    instanz = ['symbol', ['lib_id', Q(lib_id)], ['at', x, y, drehung], ['unit', 1],
               ['exclude_from_sim', 'no'], ['in_bom', 'no' if ref.startswith(('#', 'H')) or ref in NUR_SCHALTPLAN else 'yes'],
               ['on_board', 'no' if ref.startswith('#') or ref in NUR_SCHALTPLAN else 'yes'], ['dnp', 'no'], ['uuid', Q(uid('sym/' + schluessel))],
               ['property', Q('Reference'), Q(ref), ['at', rx, ry, 0], eff(verborgen=verborgen_ref, justify=rj)],
               ['property', Q('Value'), Q(wert), ['at', vx, vy, (360 - drehung) % 180], eff(justify=vj)],   # Text bleibt waagrecht
               ['property', Q('Footprint'), Q(fp), ['at', x, y, 0], eff(verborgen=True)],
               ['property', Q('Datasheet'), Q(''), ['at', x, y, 0], eff(verborgen=True)],
               ['property', Q('Description'), Q(beschreibung), ['at', x, y, 0], eff(verborgen=True)]]
    if ref in LCSC:
        instanz.append(['property', Q('LCSC'), Q(LCSC[ref]), ['at', x, y, 0], eff(verborgen=True)])
    for nr in pins(lib_id):
        instanz.append(['pin', Q(nr), ['uuid', Q(uid('pin/%s/%s' % (schluessel, nr)))]])
    instanz.append(['instances', ['project', Q(PROJEKT), ['path', Q('/' + uid('wurzel')), ['reference', Q(ref)], ['unit', 1]]]])
    return instanz


def main():
    teile, libs, nr_pwr = [], {}, [0]

    def pwr(netz, x, y, schluessel, richtung=(0, 1)):
        # Versorgungssymbol zeigt vom Pin weg: GND zeigt ungedreht nach unten, +3V3/+5V nach oben
        nr_pwr[0] += 1
        lib_id = VERSORGUNG[netz]
        libs[lib_id] = 1
        if netz == 'GND':
            drehung = {(0, 1): 0, (1, 0): 90, (0, -1): 180, (-1, 0): 270}[richtung]
        else:
            drehung = {(0, -1): 0, (-1, 0): 90, (0, 1): 180, (1, 0): 270}[richtung]
        ox, oy = richtung
        wx, wy = r(x + ox * 5.08), r(y + oy * 5.08)
        just = ['left'] if ox > 0 else (['right'] if ox < 0 else None)
        if drehung == 90 and just:                 # KiCad spiegelt die Ausrichtung bei 90° mit
            just = ['right'] if just == ['left'] else ['left']
        teile.append(symbol_instanz(lib_id, '#PWR%02d' % nr_pwr[0], netz, '', x, y, schluessel, verborgen_ref=True,
                                    drehung=drehung, felder=((x, y, None), (wx, wy, just))))

    for ref, lib_id, wert, fp, netze, (sx, sy), _, beschr in BAUTEILE:
        libs[lib_id] = 1
        teile.append(symbol_instanz(lib_id, ref, wert, fp, sx, sy, ref, beschreibung=beschr))
        for nr, (px, py, w) in pins(lib_id).items():
            ax, ay = r(sx + px), r(sy - py)                         # Pinende im Schaltplan (Y nach unten)
            ox, oy = {0: (-1, 0), 90: (0, 1), 180: (1, 0), 270: (0, -1)}[w]   # vom Symbol weg
            netz = netze.get(nr)
            if netz is None:
                teile.append(['no_connect', ['at', ax, ay], ['uuid', Q(uid('nc/%s/%s' % (ref, nr)))]])
                continue
            ex, ey = r(ax + ox * RASTER), r(ay + oy * RASTER)
            teile.append(['wire', ['pts', ['xy', ax, ay], ['xy', ex, ey]], ['stroke', ['width', 0], ['type', 'default']],
                          ['uuid', Q(uid('draht/%s/%s' % (ref, nr)))]])
            if netz in VERSORGUNG:
                pwr(netz, ex, ey, 'pwr/%s/%s' % (ref, nr), (ox, oy))
            else:
                winkel = {(-1, 0): 180, (1, 0): 0, (0, -1): 90, (0, 1): 270}[(ox, oy)]
                just = ['right', 'bottom'] if winkel in (180, 270) else ['left', 'bottom']
                teile.append(['label', Q(netz), ['at', ex, ey, winkel], ['fields_autoplaced', 'yes'],
                              eff(justify=just), ['uuid', Q(uid('label/%s/%s' % (ref, nr)))]])
    # PWR_FLAG: GND und +5V werden nur über Stecker bzw. USB gespeist
    libs['power:PWR_FLAG'] = 1
    for i, netz in enumerate(['GND', '+5V', 'VIN', 'BAT+']):
        x, y = 30.48 + 15.24 * i, 180.34
        teile.append(symbol_instanz('power:PWR_FLAG', '#FLG%02d' % (i + 1), 'PWR_FLAG', '', x, y, 'flag/' + netz, verborgen_ref=True))
        teile.append(['wire', ['pts', ['xy', x, y], ['xy', x, r(y + RASTER)]], ['stroke', ['width', 0], ['type', 'default']],
                      ['uuid', Q(uid('flagdraht/' + netz))]])
        if netz in VERSORGUNG:
            pwr(netz, x, r(y + RASTER), 'flagpwr/' + netz, (0, 1) if netz == 'GND' else (0, 1))
        else:
            teile.append(['label', Q(netz), ['at', x, r(y + RASTER), 270], ['fields_autoplaced', 'yes'],
                          eff(justify=['right', 'bottom']), ['uuid', Q(uid('flaglabel/' + netz))]])
    notizen = [
        ('Display-Augen – Trägerplatine für XIAO ESP32-S3 mit DFPlayer Mini (%g x %g mm, 4 Lagen, SMD)' % (BREITE, HOEHE), 25.4, 22.86, 2.0),
        ('Pins wie src/config.h (CARTE_XIAO_S3): SCK D8, MOSI D10, DC D3, RST D4, CS_L D1, CS_R D2, BLK D5, Nase D6, PIR D9, Akku D0, Ton D7', 25.4, 27.94, 1.27),
        ('Akku: BAT+/BAT- liegen nur als Pads auf der XIAO-Unterseite -> Kabel von dort an J7; Akku an J5. Teiler 220k/220k -> D0 (PIN_VBAT 1)', 25.4, 31.75, 1.27),
        ('5 V über J3 nur durch D1 (Seeed: sonst Rückspeisung in den USB-Port). Im reinen Akkubetrieb ist +5V spannungslos (Nase dunkel)', 25.4, 35.56, 1.27),
        ('PIR an J4: SW1 3V3 = SR602 (Standard), 5V = HC-SR505 (nur mit 5 V an J3/USB). C3/C4 gegen WLAN-Störungen', 25.4, 43.18, 1.27),
        ('U1 (XIAO) steckt auf J9/J10, U2 (DFPlayer) auf J11/J12 – U1/U2 nur im Schaltplan. Lizenz: PolyForm Noncommercial 1.0.0', 25.4, 39.37, 1.27),
        ('DFPlayer: D7 (PIN_TON) -> R5 1k -> RX, nur senden. Lautsprecher 8 Ohm an J8. SD-Karte /mp3/0001.mp3 …; ohne 5 V (Akkubetrieb) kein Ton', 25.4, 46.99, 1.27),
    ]
    for i, (t, x, y, g) in enumerate(notizen):
        teile.append(['text', Q(t), ['exclude_from_sim', 'no'], ['at', x, y, 0], eff(g, justify=['left', 'bottom']),
                      ['uuid', Q(uid('notiz/%d' % i))]])
    sch = ['kicad_sch', ['version', 20250114], ['generator', Q('eeschema')], ['generator_version', Q('9.0')],
           ['uuid', Q(uid('wurzel'))], ['paper', Q('A3')],
           ['title_block', ['title', Q('Display-Augen Trägerplatine')], ['date', Q('2026-12-28')], ['rev', Q(VERSION)],
            ['company', Q('Display-Augen (nicht-kommerziell)')],
            ['comment', 1, Q('PolyForm Noncommercial 1.0.0 – https://polyformproject.org/licenses/noncommercial/1.0.0')]],
           ['lib_symbols', *[eingebettet(l) for l in sorted(libs)]],
           *teile,
           ['sheet_instances', ['path', Q('/'), ['page', Q('1')]]], ['embedded_fonts', 'no']]
    ziel = os.path.join(PROJ, PROJEKT + '.kicad_sch')
    open(ziel, 'w', encoding='utf-8').write(schreiben(sch) + '\n')
    print(ziel)


if __name__ == '__main__':
    main()
