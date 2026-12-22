# Bauteile, Netze und Lage auf Schaltplan und Platine – eine Quelle für beide.
# Platinenkoordinaten in mm, Ursprung links oben auf der Platine (50 × 50), Y nach unten, USB-C des XIAO zeigt nach oben.
# Drehung in Grad gegen den Uhrzeigersinn (KiCad).
import uuid

PROJEKT = 'da_traeger'
BREITE = HOEHE = 50.0
LOCH = 4.0          # Abstand der Befestigungslöcher (M3) vom Rand

XH = 'Connector_JST:JST_XH_B%dB-XH-A_1x%02d_P2.50mm_Vertical'
R0603 = 'Resistor_SMD:R_0603_1608Metric'
C0603 = 'Capacitor_SMD:C_0603_1608Metric'


def uid(name):
    return str(uuid.uuid5(uuid.NAMESPACE_URL, 'da_traeger/' + name))


# ref, Symbol, Wert, Footprint, {Pin: Netz}, Schaltplan (x, y), Platine (x, y, Drehung), Beschreibung
DISPLAY = lambda cs: {'1': '+3V3', '2': 'GND', '3': 'SCK', '4': 'MOSI', '5': 'DC', '6': cs, '7': 'RST', '8': 'BLK'}
BAUTEILE = [
    ('U1', 'da_traeger:XIAO_ESP32S3', 'XIAO ESP32-S3', 'Seeed_Studio_XIAO_Series:XIAO-ESP32-S3-DIP',
     {'1': 'VBAT_ADC', '2': 'CS_L', '3': 'CS_R', '4': 'DC', '5': 'RST', '6': 'BLK', '7': 'NOSE_IO',
      '8': None, '9': 'SCK', '10': 'PIR', '11': 'MOSI', '12': '+3V3', '13': 'GND', '14': '+5V'},
     (120.65, 88.9), (25.0, 11.12, 90), 'auf 2x Buchsenleiste 1x7, 2,54 mm, 8,5 mm hoch'),
    ('J1', 'Connector_Generic:Conn_01x08', 'Display L', XH % (8, 8), DISPLAY('CS_L'), (205.74, 63.5), (4.5, 21.9, -90),
     'GC9A01 linkes Auge (VCC GND SCL SDA DC CS RST BLK)'),
    ('J2', 'Connector_Generic:Conn_01x08', 'Display R', XH % (8, 8), DISPLAY('CS_R'), (205.74, 104.14), (45.5, 21.9, -90),
     'GC9A01 rechtes Auge (VCC GND SCL SDA DC CS RST BLK)'),
    ('J3', 'Connector_Generic:Conn_01x02', '5V IN', XH % (2, 2), {'1': 'VIN', '2': 'GND'}, (25.4, 139.7), (36.0, 45.5, 0),
     'Stromversorgung 5 V'),
    ('D1', 'Device:D_Schottky', 'SS14', 'Diode_SMD:D_SMA', {'1': '+5V', '2': 'VIN'},
     (55.88, 137.16), (38.6, 9.5, 0), 'Schutz gegen Rückspeisung in den USB-Port'),
    ('C1', 'Device:C', '22u 25V', 'Capacitor_SMD:C_1206_3216Metric', {'1': '+5V', '2': 'GND'},
     (86.36, 144.78), (38.6, 13.2, 0), 'Puffer 5 V'),
    ('R4', 'Device:R', '2k2', R0603, {'1': '+3V3', '2': 'LED_A'}, (124.46, 139.7), (40.9, 16.6, 0), 'LED-Vorwiderstand (~0,7 mA)'),
    ('D2', 'Device:LED', 'LED rot', 'LED_SMD:LED_0603_1608Metric', {'1': 'GND', '2': 'LED_A'}, (139.7, 147.32), (37.6, 16.6, 0),
     'Betriebsanzeige an 3,3 V'),
    ('J5', 'Connector_Generic:Conn_01x02', 'AKKU', XH % (2, 2), {'1': 'BAT+', '2': 'GND'}, (25.4, 50.8), (4.4, 11.0, -90),
     'LiPo 1S'),
    ('J7', 'Connector_Generic:Conn_01x02', 'XIAO BAT', XH % (2, 2), {'1': 'BAT+', '2': 'GND'}, (25.4, 76.2), (11.5, 3.5, -90),
     'Kabel zu den BAT-Pads auf der XIAO-Unterseite'),
    ('R2', 'Device:R', '220k', R0603, {'1': 'BAT+', '2': 'VBAT_ADC'}, (60.96, 50.8), (9.5, 12.0, 90), 'Spannungsteiler oben'),
    ('R3', 'Device:R', '220k', R0603, {'1': 'VBAT_ADC', '2': 'GND'}, (60.96, 83.82), (11.5, 12.0, 90), 'Spannungsteiler unten'),
    ('C2', 'Device:C', '100n', C0603, {'1': 'VBAT_ADC', '2': 'GND'}, (76.2, 83.82),
     (13.5, 12.0, 90), 'Glättung Akkumessung'),
    ('J6', 'Connector_Generic:Conn_01x03', 'NASE', XH % (3, 3), {'1': '+5V', '2': 'NOSE_DIN', '3': 'GND'}, (205.74, 139.7),
     (12.0, 45.5, 0), 'WS2812B (5 V, DIN, GND)'),
    ('R1', 'Device:R', '330', R0603, {'1': 'NOSE_IO', '2': 'NOSE_DIN'}, (180.34, 139.7), (14.5, 39.5, 0), 'Serienwiderstand Datenleitung'),
    ('J4', 'Connector_Generic:Conn_01x03', 'PIR', XH % (3, 3), {'1': 'PIR_VCC', '2': 'PIR', '3': 'GND'}, (243.84, 139.7),
     (24.3, 45.5, 0), 'Bewegungsmelder SR602 (3,3 V) oder HC-SR505 (5 V, SW1 umschalten) – VCC, OUT, GND'),
    ('SW1', 'Switch:SW_SPDT', 'PIR 3V3/5V', 'Button_Switch_SMD:SW_SPDT_PCM12',
     {'1': '+3V3', '2': 'PIR_VCC', '3': '+5V'}, (233.68, 170.18), (32.0, 38.4, 0),
     'Schiebeschalter Versorgung PIR: 3,3 V für SR602, 5 V für HC-SR505'),
    ('C3', 'Device:C', '100n', C0603, {'1': 'PIR_VCC', '2': 'GND'}, (256.54, 172.72), (20.5, 38.9, 90),
     'Entstörung PIR gegen WLAN'),
    ('C4', 'Device:C', '10u', 'Capacitor_SMD:C_0805_2012Metric', {'1': 'PIR_VCC', '2': 'GND'}, (269.24, 172.72),
     (23.0, 38.9, 90), 'Puffer PIR-Versorgung'),
] + [('H%d' % (i + 1), 'Mechanical:MountingHole', 'M3', 'MountingHole:MountingHole_3.2mm_M3', {},
      (252.73 + 7.62 * i, 30.48), (x, y, 0), 'Befestigung M3') for i, (x, y) in
     enumerate([(LOCH, LOCH), (BREITE - LOCH, LOCH), (LOCH, HOEHE - LOCH), (BREITE - LOCH, HOEHE - LOCH)])]

# LCSC-Teilenummern für die Bestückung bei JLCPCB („Basic Parts“ außer SW1, geprüft 2026-12-22 im JLCPCB-Katalog)
LCSC = {'R1': 'C23138', 'R2': 'C22961', 'R3': 'C22961', 'R4': 'C4190', 'C1': 'C12891', 'C2': 'C14663',
        'D1': 'C2480', 'D2': 'C2286', 'C3': 'C14663', 'C4': 'C15850',
        'SW1': 'C221841'}   # SW1 C&K PCM12SMTR: kein Basic Part (Extended, ~1,26 $)

# Netzklassen: Leiterbahnbreite in mm
POWER_NETZE = ['VIN', '+5V', '+3V3', 'BAT+', 'PIR_VCC']
MASSE = 'GND'
