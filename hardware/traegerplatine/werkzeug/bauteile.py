# Bauteile, Netze und Lage auf Schaltplan und Platine – eine Quelle für beide.
# Platinenkoordinaten in mm, Ursprung links oben auf der Platine (50 × 70), Y nach unten, USB-C des XIAO zeigt nach oben.
# Drehung in Grad gegen den Uhrzeigersinn (KiCad). 4 Lagen, alle Teile außer den Modulen SMD (Bestückung JLCPCB).
# XIAO und DFPlayer stecken auf SMD-Buchsenleisten (J9/J10, J11/J12); ihre Symbole U1/U2 stehen nur im Schaltplan.
import uuid

PROJEKT = 'da_traeger'
BREITE, HOEHE = 50.0, 70.0
LOCH = 4.0          # Abstand der Befestigungslöcher (M3) vom Rand
VERSION = '2.1'

XH = 'da_traeger:DA_XH_SMD_1x%02d_P2.54_Vertical'
R0603 = 'Resistor_SMD:R_0603_1608Metric'
C0603 = 'Capacitor_SMD:C_0603_1608Metric'
C0805 = 'Capacitor_SMD:C_0805_2012Metric'
BUCHSE7 = 'da_traeger:DA_Buchse_SMD_1x07_P2.54_H8.5'
BUCHSE8 = 'da_traeger:DA_Buchse_SMD_1x08_P2.54_H5.0'


def uid(name):
    return str(uuid.uuid5(uuid.NAMESPACE_URL, 'da_traeger/' + name))


# XIAO-Pins (Seeed-Nummerierung, USB oben: links 1–7 = D0–D6, rechts von oben 14 = 5V … 8 = D7)
XIAO = {'1': 'VBAT_ADC', '2': 'CS_L', '3': 'CS_R', '4': 'DC', '5': 'RST', '6': 'BLK', '7': 'NOSE_IO',
        '8': 'TON_TX', '9': 'SCK', '10': 'PIR', '11': 'MOSI', '12': '+3V3', '13': 'GND', '14': '+5V'}
# DFPlayer-Pins (Draufsicht, SD-Schlitz unten: links 1–8 von oben, rechts 16–9 von oben)
DFP = {'1': '+5V', '2': 'DFP_RX', '3': None, '4': None, '5': None, '6': 'SPK1', '7': 'GND', '8': 'SPK2',
       '9': None, '10': 'GND', '11': None, '12': None, '13': None, '14': None, '15': None, '16': None}

# Rasterlage der Module auf der Platine
XIAO_X, XIAO_Y = 25.0, 11.12        # Mitte des Pinrasters (Reihen 15,24 mm)
DFP_X, DFP_Y = 25.0, 59.64          # Mitte des Pinrasters (Reihen 18,03 mm); SD-Schlitz 0,2 mm vor der Unterkante

# ref, Symbol, Wert, Footprint, {Pin: Netz}, Schaltplan (x, y), Platine (x, y, Drehung), Beschreibung
DISPLAY = lambda cs: {'1': '+3V3', '2': 'GND', '3': 'SCK', '4': 'MOSI', '5': 'DC', '6': cs, '7': 'RST', '8': 'BLK'}
BAUTEILE = [
    ('U1', 'da_traeger:XIAO_ESP32S3', 'XIAO ESP32-S3', '', XIAO, (120.65, 88.9), None, 'steckt auf J9/J10'),
    ('J9', 'Connector_Generic:Conn_01x07', 'XIAO links', BUCHSE7, {str(k): XIAO[str(k)] for k in range(1, 8)},
     (284.48, 50.8), (XIAO_X - 7.62, XIAO_Y, 270), 'Buchsenleiste XIAO D0–D6 (Pin 1 = D0, oben)'),
    ('J10', 'Connector_Generic:Conn_01x07', 'XIAO rechts', BUCHSE7, {str(k): XIAO[str(15 - k)] for k in range(1, 8)},
     (335.28, 50.8), (XIAO_X + 7.62, XIAO_Y, 270), 'Buchsenleiste XIAO 5V, GND, 3V3, D10–D7 (Pin 1 = 5V, oben)'),
    ('U2', 'da_traeger:DFPlayer_Mini', 'DFPlayer Mini', '', DFP, (309.88, 116.84), None, 'steckt auf J11/J12'),
    ('J11', 'Connector_Generic:Conn_01x08', 'DFPlayer links', BUCHSE8, {str(k): DFP[str(k)] for k in range(1, 9)},
     (284.48, 165.1), (DFP_X - 9.015, DFP_Y, 270), 'Buchsenleiste DFPlayer VCC … SPK2 (Pin 1 = VCC, oben)'),
    ('J12', 'Connector_Generic:Conn_01x08', 'DFPlayer rechts', BUCHSE8, {str(k): DFP[str(17 - k)] for k in range(1, 9)},
     (335.28, 165.1), (DFP_X + 9.015, DFP_Y, 270), 'Buchsenleiste DFPlayer BUSY … IO1 (Pin 1 = BUSY, oben)'),
    ('R5', 'Device:R', '1k', R0603, {'1': 'TON_TX', '2': 'DFP_RX'}, (365.76, 109.22), (27.0, 52.6, 90),
     'Serienwiderstand TX → RX des DFPlayers (gegen Brummen)'),
    ('C5', 'Device:C', '22u', C0805, {'1': '+5V', '2': 'GND'}, (365.76, 142.24), (21.6, 52.6, 90), 'Puffer DFPlayer'),
    ('C6', 'Device:C', '100n', C0603, {'1': '+5V', '2': 'GND'}, (378.46, 142.24), (24.1, 52.6, 90), 'Entkopplung DFPlayer'),
    ('J8', 'Connector_Generic:Conn_01x02', 'LAUTSPRECHER', XH % 2, {'1': 'SPK1', '2': 'SPK2'}, (378.46, 109.22),
     (5.8, 54.2, 90), 'Lautsprecher 8 Ω, bis 3 W'),
    ('J1', 'Connector_Generic:Conn_01x08', 'Display L', XH % 8, DISPLAY('CS_L'), (205.74, 63.5), (5.6, 32.1, 90),
     'GC9A01 linkes Auge (VCC GND SCL SDA DC CS RST BLK)'),
    ('J2', 'Connector_Generic:Conn_01x08', 'Display R', XH % 8, DISPLAY('CS_R'), (205.74, 104.14), (44.4, 32.1, 270),
     'GC9A01 rechtes Auge (VCC GND SCL SDA DC CS RST BLK)'),
    ('J3', 'Connector_Generic:Conn_01x02', '5V IN', XH % 2, {'1': 'VIN', '2': 'GND'}, (25.4, 139.7), (44.2, 54.2, 270),
     'Stromversorgung 5 V'),
    ('D1', 'Device:D_Schottky', 'SS14', 'Diode_SMD:D_SMA', {'1': '+5V', '2': 'VIN'},
     (55.88, 137.16), (25.0, 5.6, 90), 'Schutz gegen Rückspeisung in den USB-Port (unter dem XIAO)'),
    ('C1', 'Device:C', '22u 25V', 'Capacitor_SMD:C_1206_3216Metric', {'1': '+5V', '2': 'GND'},
     (86.36, 144.78), (25.0, 12.0, 90), 'Puffer 5 V (unter dem XIAO)'),
    ('R4', 'Device:R', '2k2', R0603, {'1': '+3V3', '2': 'LED_A'}, (124.46, 139.7), (27.4, 24.9, 0), 'LED-Vorwiderstand (~0,7 mA)'),
    ('D2', 'Device:LED', 'LED rot', 'LED_SMD:LED_0603_1608Metric', {'1': 'GND', '2': 'LED_A'}, (139.7, 147.32), (22.6, 24.9, 180),
     'Betriebsanzeige an 3,3 V'),
    ('J5', 'Connector_Generic:Conn_01x02', 'AKKU', XH % 2, {'1': 'BAT+', '2': 'GND'}, (25.4, 50.8), (6.0, 13.2, 90),
     'LiPo 1S'),
    ('J7', 'Connector_Generic:Conn_01x02', 'XIAO BAT', XH % 2, {'1': 'BAT+', '2': 'GND'}, (25.4, 76.2), (44.0, 13.2, 270),
     'Kabel zu den BAT-Pads auf der XIAO-Unterseite'),
    ('R2', 'Device:R', '220k', R0603, {'1': 'BAT+', '2': 'VBAT_ADC'}, (60.96, 50.8), (22.6, 17.0, 90), 'Spannungsteiler oben (unter dem XIAO)'),
    ('R3', 'Device:R', '220k', R0603, {'1': 'VBAT_ADC', '2': 'GND'}, (60.96, 83.82), (25.0, 17.0, 90), 'Spannungsteiler unten (unter dem XIAO)'),
    ('C2', 'Device:C', '100n', C0603, {'1': 'VBAT_ADC', '2': 'GND'}, (76.2, 83.82),
     (27.4, 17.0, 90), 'Glättung Akkumessung (unter dem XIAO)'),
    ('J6', 'Connector_Generic:Conn_01x03', 'NASE', XH % 3, {'1': '+5V', '2': 'NOSE_DIN', '3': 'GND'}, (205.74, 139.7),
     (18.0, 44.0, 180), 'WS2812B (5 V, DIN, GND)'),
    ('R1', 'Device:R', '330', R0603, {'1': 'NOSE_IO', '2': 'NOSE_DIN'}, (180.34, 139.7), (15.2, 35.4, 90), 'Serienwiderstand Datenleitung'),
    ('J4', 'Connector_Generic:Conn_01x03', 'PIR', XH % 3, {'1': 'PIR_VCC', '2': 'PIR', '3': 'GND'}, (243.84, 139.7),
     (32.0, 44.0, 180), 'Bewegungsmelder SR602 (3,3 V) oder HC-SR505 (5 V, SW1 umschalten) – VCC, OUT, GND'),
    ('SW1', 'Switch:SW_SPDT', 'PIR 3V3/5V', 'Button_Switch_SMD:SW_SPDT_PCM12',
     {'1': '+3V3', '2': 'PIR_VCC', '3': '+5V'}, (233.68, 170.18), (31.6, 33.6, 0),
     'Schiebeschalter Versorgung PIR: 3,3 V für SR602, 5 V für HC-SR505'),
    ('C3', 'Device:C', '100n', C0603, {'1': 'PIR_VCC', '2': 'GND'}, (256.54, 172.72), (21.8, 35.4, 90),
     'Entstörung PIR gegen WLAN'),
    ('C4', 'Device:C', '10u', C0805, {'1': 'PIR_VCC', '2': 'GND'}, (269.24, 172.72),
     (19.4, 35.4, 90), 'Puffer PIR-Versorgung'),
] + [('H%d' % (i + 1), 'Mechanical:MountingHole', 'M3', 'MountingHole:MountingHole_3.2mm_M3', {},
      (252.73 + 7.62 * i, 30.48), (x, y, 0), 'Befestigung M3') for i, (x, y) in
     enumerate([(LOCH, LOCH), (BREITE - LOCH, LOCH), (LOCH, HOEHE - LOCH), (BREITE - LOCH, HOEHE - LOCH)])]

# Nur auf der Platine: Umrisse der aufgesteckten Module (Bestückungsdruck, 3D-Ansicht), ohne Schaltplansymbol
UMRISSE = [('X1', 'da_traeger:DA_XIAO_ESP32S3_Umriss', (XIAO_X, XIAO_Y, 90)),
           ('X2', 'da_traeger:DA_DFPlayer_Mini_Umriss', (DFP_X, DFP_Y, 0))]

# LCSC-Teilenummern für die Bestückung bei JLCPCB (geprüft 2026-12-28 im JLCPCB-Katalog).
# Basic Parts: Widerstände, Kondensatoren, D1, D2. Extended: SW1, alle Stecker und Buchsenleisten.
LCSC = {'R1': 'C23138', 'R2': 'C22961', 'R3': 'C22961', 'R4': 'C4190', 'R5': 'C21190',
        'C1': 'C12891', 'C2': 'C14663', 'C3': 'C14663', 'C4': 'C15850', 'C5': 'C45783', 'C6': 'C14663',
        'D1': 'C2480', 'D2': 'C2286',
        'SW1': 'C221841',                                   # C&K PCM12SMTR
        'J1': 'C146131', 'J2': 'C146131',                   # XH 8-polig stehend SMD (BOOMELE, Raster 2,54)
        'J4': 'C146126', 'J6': 'C146126',                   # XH 3-polig
        'J3': 'C146125', 'J5': 'C146125', 'J7': 'C146125', 'J8': 'C146125',   # XH 2-polig
        'J9': 'C46635843', 'J10': 'C46635843',              # Buchsenleiste 1x7 SMD 8,5 mm (XIAO)
        'J11': 'C55218892', 'J12': 'C55218892'}             # Buchsenleiste 1x8 SMD 5,0 mm (DFPlayer)
NUR_SCHALTPLAN = {'U1', 'U2'}                               # Module: Symbol nur im Schaltplan

# Netzklassen: Leiterbahnbreite in mm
POWER_NETZE = ['VIN', '+5V', '+3V3', 'BAT+', 'PIR_VCC', 'SPK1', 'SPK2']
MASSE = 'GND'
