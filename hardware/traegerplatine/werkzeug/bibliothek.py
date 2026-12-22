#!/usr/bin/env python3
# Projektbibliothek der Trägerplatine:
#  - Seeed-Footprint XIAO-ESP32-S3-DIP (OPL_Kicad_Library, CC BY-SA 4.0) für KiCad 9 bereinigen
#  - eigenes 14-Pin-Symbol XIAO_ESP32S3 (Seeeds aktuelles Symbol liegt nur im KiCad-10-Format vor)
# Aufruf: python3 bibliothek.py <Original-Footprint>   (holen: werkzeug/hole_seeed.sh)
import os
import sys
import uuid

from sexpr import Q, kind, kinder, lesen, schreiben

HIER = os.path.dirname(os.path.abspath(__file__))
PROJ = os.path.dirname(HIER)
BIB = os.path.join(PROJ, 'bibliothek')
SEEED_COMMIT = 'b0035c51eb0348bb3e165fdb2f2765fa3d1d17bd'

# Lage des STEP-Modells relativ zum Footprint (Ursprung = Mitte des Pinrasters, USB zeigt nach +X).
# Z = Höhe der Buchsenleiste (Standard 8,5 mm), auf der das Modul steckt. Im 3D-Rendering geprüft.
MODELL = {'offset': (-1.778, -6.1722, 8.5), 'rotate': (-90, 0, 0)}


def footprint(quelle):
    fp = lesen(open(quelle, encoding='utf-8').read())
    neu = []
    for e in fp:
        if isinstance(e, list) and e:
            if e[0] == 'pad' and e[2] == 'smd':
                continue                                   # Zusatz-SMD-Pads (gleiche Nummer wie die Bohrungen) entfernen
            if e[0] == 'model':
                continue                                   # ${AMZPATH}-Modelle anderer XIAO-Boards entfernen
            if e[0] == 'attr':
                e = ['attr', 'through_hole']
            if e[0] == 'version':
                e = ['version', '20241229']
            if e[0] == 'generator_version':
                e = ['generator_version', Q('9.0')]
            if e[0] == 'property' and e[1] == 'Description':
                e[2] = Q('Seeed Studio XIAO ESP32-S3, steckbar auf 2x 1x7 Buchsenleisten 2,54 mm (Reihenabstand 15,24 mm)')
        neu.append(e)
    # Herkunft und Lizenz (Namensnennung nach CC BY-SA 4.0)
    eig = ['property', Q('Quelle'),
           Q('Seeed Studio, github.com/Seeed-Studio/OPL_Kicad_Library @ %s, CC BY-SA 4.0, '
             'angepasst (SMD-Zusatzpads und fremde 3D-Modelle entfernt, Attribut THT, eigenes 3D-Modell)' % SEEED_COMMIT[:8]),
           ['at', 0, 0, 0], ['layer', Q('F.Fab')], ['hide', 'yes'], ['uuid', Q(str(uuid.uuid5(uuid.NAMESPACE_URL, 'da-xiao-quelle')))],
           ['effects', ['font', ['size', 1, 1], ['thickness', 0.15]]]]
    stelle = max(i for i, e in enumerate(neu) if isinstance(e, list) and e and e[0] == 'property') + 1
    neu.insert(stelle, eig)
    o, r = MODELL['offset'], MODELL['rotate']
    neu.insert(len(neu) - (1 if kind(neu, 'embedded_fonts') else 0),
               ['model', Q('${KIPRJMOD}/3d/XIAO-ESP32S3 v2.step'),
                ['offset', ['xyz', *o]], ['scale', ['xyz', 1, 1, 1]], ['rotate', ['xyz', *r]]])
    pads = [e for e in neu if isinstance(e, list) and e and e[0] == 'pad']
    assert len(pads) == 14 and all(p[2] == 'thru_hole' for p in pads), 'erwartet 14 Durchsteck-Pads'
    ziel = os.path.join(BIB, 'Seeed_Studio_XIAO_Series.pretty', 'XIAO-ESP32-S3-DIP.kicad_mod')
    open(ziel, 'w', encoding='utf-8').write(schreiben(neu) + '\n')
    return ziel


# Pinbelegung wie Seeed (Draufsicht, USB oben): links 1..7 = D0..D6, rechts von oben 14 = 5V, 13 = GND, 12 = 3V3, 11..8 = D10..D7
PINS = [
    ('1', 'D0/A0/GPIO1', 'bidirectional'), ('2', 'D1/A1/GPIO2', 'bidirectional'), ('3', 'D2/A2/GPIO3', 'bidirectional'),
    ('4', 'D3/A3/GPIO4', 'bidirectional'), ('5', 'D4/SDA/GPIO5', 'bidirectional'), ('6', 'D5/SCL/GPIO6', 'bidirectional'),
    ('7', 'D6/TX/GPIO43', 'bidirectional'),
    ('14', '5V', 'passive'), ('13', 'GND', 'power_in'), ('12', '3V3', 'power_out'), ('11', 'D10/MOSI/GPIO9', 'bidirectional'),
    ('10', 'D9/MISO/GPIO8', 'bidirectional'), ('9', 'D8/SCK/GPIO7', 'bidirectional'), ('8', 'D7/RX/GPIO44', 'bidirectional'),
]


def symbol():
    f = lambda: ['effects', ['font', ['size', 1.27, 1.27]]]
    fh = lambda: ['effects', ['font', ['size', 1.27, 1.27]], ['hide', 'yes']]
    s = ['symbol', Q('XIAO_ESP32S3'), ['exclude_from_sim', 'no'], ['in_bom', 'yes'], ['on_board', 'yes'],
         ['property', Q('Reference'), Q('U'), ['at', 0, 11.43, 0], f()],
         ['property', Q('Value'), Q('XIAO_ESP32S3'), ['at', 0, -11.43, 0], f()],
         ['property', Q('Footprint'), Q('Seeed_Studio_XIAO_Series:XIAO-ESP32-S3-DIP'), ['at', 0, -13.97, 0], fh()],
         ['property', Q('Datasheet'), Q('https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/'), ['at', 0, -16.51, 0], fh()],
         ['property', Q('Description'), Q('Seeed Studio XIAO ESP32-S3 (steckbar, 14 Randpins)'), ['at', 0, 0, 0], fh()],
         ['symbol', Q('XIAO_ESP32S3_0_1'),
          ['rectangle', ['start', -17.78, 10.16], ['end', 17.78, -10.16], ['stroke', ['width', 0.254], ['type', 'default']],
           ['fill', ['type', 'background']]],
          ['text', Q('USB'), ['at', 0, 8.89, 0], f()]],
         ['symbol', Q('XIAO_ESP32S3_1_1')],
         ['embedded_fonts', 'no']]
    einheit = s[-2]
    for i, (nr, name, typ) in enumerate(PINS):
        links = i < 7
        y = 7.62 - 2.54 * (i % 7)
        einheit.append(['pin', typ, 'line', ['at', -20.32 if links else 20.32, y, 0 if links else 180], ['length', 2.54],
                        ['name', Q(name), f()], ['number', Q(nr), f()]])
    bib = ['kicad_symbol_lib', ['version', 20241209], ['generator', Q('da_traeger')], ['generator_version', Q('9.0')], s]
    ziel = os.path.join(BIB, 'da_traeger.kicad_sym')
    open(ziel, 'w', encoding='utf-8').write(schreiben(bib) + '\n')
    return ziel


if __name__ == '__main__':
    os.makedirs(os.path.join(BIB, 'Seeed_Studio_XIAO_Series.pretty'), exist_ok=True)
    print(footprint(sys.argv[1]))
    print(symbol())
