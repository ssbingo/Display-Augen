#!/usr/bin/env python3
# Symbole der Trägerplatine (bibliothek/da_traeger.kicad_sym):
#  - XIAO_ESP32S3: 14 Randpins (Seeeds aktuelles Symbol liegt nur im KiCad-10-Format vor)
#  - DFPlayer_Mini: 16 Pins wie das Modul (Draufsicht: links 1–8, rechts 16–9)
# Beide Module stecken auf Buchsenleisten; die Symbole stehen nur im Schaltplan (on_board no), auf der Platine sind es
# die Buchsenleisten J9/J10 bzw. J11/J12. Footprints: werkzeug/footprints.py.
import os

from sexpr import Q, schreiben

HIER = os.path.dirname(os.path.abspath(__file__))
PROJ = os.path.dirname(HIER)
BIB = os.path.join(PROJ, 'bibliothek')

# Pinbelegung wie Seeed (Draufsicht, USB oben): links 1..7 = D0..D6, rechts von oben 14 = 5V, 13 = GND, 12 = 3V3, 11..8 = D10..D7
PINS = [
    ('1', 'D0/A0/GPIO1', 'bidirectional'), ('2', 'D1/A1/GPIO2', 'bidirectional'), ('3', 'D2/A2/GPIO3', 'bidirectional'),
    ('4', 'D3/A3/GPIO4', 'bidirectional'), ('5', 'D4/SDA/GPIO5', 'bidirectional'), ('6', 'D5/SCL/GPIO6', 'bidirectional'),
    ('7', 'D6/TX/GPIO43', 'bidirectional'),
    ('14', '5V', 'passive'), ('13', 'GND', 'power_in'), ('12', '3V3', 'power_out'), ('11', 'D10/MOSI/GPIO9', 'bidirectional'),
    ('10', 'D9/MISO/GPIO8', 'bidirectional'), ('9', 'D8/SCK/GPIO7', 'bidirectional'), ('8', 'D7/RX/GPIO44', 'bidirectional'),
]


DFPLAYER = [
    ('1', 'VCC', 'power_in'), ('2', 'RX', 'input'), ('3', 'TX', 'output'), ('4', 'DAC_R', 'output'), ('5', 'DAC_L', 'output'),
    ('6', 'SPK1', 'output'), ('7', 'GND', 'power_in'), ('8', 'SPK2', 'output'),
    ('16', 'BUSY', 'output'), ('15', 'USB-', 'bidirectional'), ('14', 'USB+', 'bidirectional'), ('13', 'ADKEY2', 'input'),
    ('12', 'ADKEY1', 'input'), ('11', 'IO2', 'input'), ('10', 'GND', 'passive'), ('9', 'IO1', 'input'),
]


def symbol_bau(name, ref, pins, beschreibung, datenblatt, text, hb=10.16, breite=17.78):
    f = lambda: ['effects', ['font', ['size', 1.27, 1.27]]]
    fh = lambda: ['effects', ['font', ['size', 1.27, 1.27]], ['hide', 'yes']]
    n = len(pins) // 2
    s = ['symbol', Q(name), ['exclude_from_sim', 'no'], ['in_bom', 'no'], ['on_board', 'no'],
         ['property', Q('Reference'), Q(ref), ['at', 0, hb + 1.27, 0], f()],
         ['property', Q('Value'), Q(name), ['at', 0, -hb - 1.27, 0], f()],
         ['property', Q('Footprint'), Q(''), ['at', 0, -hb - 3.81, 0], fh()],
         ['property', Q('Datasheet'), Q(datenblatt), ['at', 0, -hb - 6.35, 0], fh()],
         ['property', Q('Description'), Q(beschreibung), ['at', 0, 0, 0], fh()],
         ['symbol', Q(name + '_0_1'),
          ['rectangle', ['start', -breite, hb], ['end', breite, -hb], ['stroke', ['width', 0.254], ['type', 'default']],
           ['fill', ['type', 'background']]],
          ['text', Q(text), ['at', 0, hb - 1.27, 0], f()]],
         ['symbol', Q(name + '_1_1')],
         ['embedded_fonts', 'no']]
    einheit = s[-2]
    for i, (nr, pname, typ) in enumerate(pins):
        links = i < n
        y = (n - 1) / 2 * 2.54 - 2.54 * (i % n)
        einheit.append(['pin', typ, 'line', ['at', -(breite + 2.54) if links else breite + 2.54, round(y, 4), 0 if links else 180],
                        ['length', 2.54], ['name', Q(pname), f()], ['number', Q(nr), f()]])
    return s


def symbol():
    xiao = symbol_bau('XIAO_ESP32S3', 'U', PINS, 'Seeed Studio XIAO ESP32-S3 (steckbar auf J9/J10, 14 Randpins)',
                      'https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/', 'USB')
    dfp = symbol_bau('DFPlayer_Mini', 'U', DFPLAYER, 'DFPlayer Mini MP3-Modul (steckbar auf J11/J12)',
                     'https://wiki.dfrobot.com/dfr0299', 'SD', hb=11.43, breite=12.7)
    bib = ['kicad_symbol_lib', ['version', 20241209], ['generator', Q('da_traeger')], ['generator_version', Q('9.0')], xiao, dfp]
    ziel = os.path.join(BIB, 'da_traeger.kicad_sym')
    open(ziel, 'w', encoding='utf-8').write(schreiben(bib) + '\n')
    return ziel


if __name__ == '__main__':
    print(symbol())
