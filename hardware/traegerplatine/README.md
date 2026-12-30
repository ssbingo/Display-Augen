# Trägerplatine für XIAO ESP32-S3 (Display-Augen)

Platine **v2.1**: 50 × 70 mm, vierlagig, 1,6 mm, vier M3-Löcher in den Ecken (4 mm vom Rand). Der Seeed Studio
XIAO ESP32-S3 und ein **DFPlayer Mini** (Ton bei Bewegung) werden auf SMD-Buchsenleisten gesteckt. Alle Anschlüsse
sind steckbar (stehende XH-Stecker in SMD, Raster 2,54 mm). **Alle Teile sind SMD und werden von JLCPCB bestückt**,
von Hand gelötet wird nichts mehr. Die zweilagige Fassung v1.0 (50 × 50 mm, ohne DFPlayer, THT-Stecker) steht in der
Git-Geschichte (Stand vor PR #21).

![Oberseite](doku/platine_top.png)

| Datei | Inhalt |
|---|---|
| `da_traeger.kicad_pro/_sch/_pcb` | KiCad-9-Projekt |
| `fertigung/da_traeger_gerber_jlcpcb.zip` | Gerber- und Bohrdaten (4 Lagen) |
| `fertigung/da_traeger_bom_jlcpcb.csv` | Stückliste mit LCSC-Nummern |
| `fertigung/da_traeger_cpl_jlcpcb.csv` | Bestückungsliste (Positionen, Drehung) |
| `doku/` | Schaltplan als PDF, Ansichten oben, unten, seitlich, Bohrbild der Befestigungslöcher (`befestigung.png/.pdf/.svg`), Bestückungszeichnung (`bestueckung.png`), 1:1-Ausdruck (`platine_1zu1.pdf`) |
| `passprobe/` | Druckteil zum Prüfen des Gehäuses: Platine 1:1 mit Hüllen der Stecker und Module (Creality Print V8 und STL), erzeugt von `werkzeug/passprobe.py` |

## Anschlüsse

| Stecker | Pins (1 → n) | Zweck |
|---|---|---|
| J1 DISPLAY L | VCC (3,3 V), GND, SCL, SDA, DC, CS, RST, BLK | linkes Auge, CS = D1 |
| J2 DISPLAY R | VCC (3,3 V), GND, SCL, SDA, DC, CS, RST, BLK | rechtes Auge, CS = D2 |
| J3 5V IN | +5 V, GND | Stromversorgung, über Schottky-Diode D1 |
| J6 NASE | +5 V, DIN, GND | WS2812B, Daten von D6 über 330 Ω |
| J4 PIR | VCC (3,3 V oder 5 V, Schalter SW1), OUT, GND | Bewegungsmelder SR602 oder HC-SR505 an D9 |
| J5 AKKU | BAT+, GND | LiPo 1S, Spannungsteiler 220k/220k an D0 |
| J7 XIAO BAT | BAT+, GND | Kabel zu den BAT-Pads auf der XIAO-Unterseite |
| J8 LAUTSPR. | SPK1, SPK2 | Lautsprecher 8 Ω (bis 3 W) am DFPlayer |
| J9/J10 | Buchsenleisten 1 × 7, 8,5 mm | XIAO ESP32-S3, USB-C zeigt zur Oberkante |
| J11/J12 | Buchsenleisten 1 × 8, 5,0 mm | DFPlayer Mini, SD-Schlitz zur Unterkante („SD“) |

Die Pinnamen stehen neben den Display-Steckern auf beiden Seiten der Platine, die aller Stecker auf der
Rückseite. Die Reihenfolge an J1/J2 folgt der Beschriftung der GC9A01-Module (VCC GND SCL SDA DC CS RST BLK).
Vor dem Crimpen mit dem eigenen Display vergleichen: Manche Module haben eine andere Reihenfolge.

Belegung wie in `src/config.h` (Block `CARTE_XIAO_S3`): SCK D8, MOSI D10, DC D3, RST D4, CS D1/D2, BLK D5,
Nase D6, PIR D9, Akkumessung D0, DFPlayer D7. Der PIR liegt auf D9 (GPIO8), weil nur GPIO0–21 den ESP32-S3 aus dem
Tiefschlaf wecken können (D7 = GPIO44 kann das nicht). Bewegungsmelder und Akkumessung sind in der Firmware
eingebaut (`PIN_PIR` 8, `PIN_VBAT` 1 in `src/da_config.h`) und werden in der App unter Einstellungen → Sensoren
oder in Home Assistant eingeschaltet, Standard ist aus.

### Ton bei Bewegung (DFPlayer Mini)

- Der DFPlayer steckt auf J11/J12 (Reihenabstand 18,03 mm, Maße nach der DFRobot-Zeichnung DFR0299 v1.1; HW-247A
  und andere Nachbauten haben dieselbe Belegung). Pin 1 (VCC) oben links, der SD-Schlitz zeigt zur Unterkante, die
  Karte lässt sich also wechseln, ohne das Modul abzuziehen.
- D7 (GPIO44) → R5 1 kΩ → RX des DFPlayers. Die Firmware sendet nur (`src/da_ton.h`), TX und BUSY bleiben offen.
  Der Widerstand dämpft das bekannte Brummen, wenn 3,3-V-Logik auf den 5-V-Player trifft.
- Versorgung +5V mit C5 (22 µF) und C6 (100 nF) direkt am Modul. Im reinen Akkubetrieb ist +5V spannungslos,
  dann spielt der DFPlayer nicht.
- Lautsprecher an J8 (SPK1/SPK2, Polung egal). SPK1/SPK2 sind bei manchen Nachbauten gegenüber DFRobot vertauscht;
  für einen einzelnen Lautsprecher spielt das keine Rolle.
- SD-Karte (FAT32): Ordner `mp3` mit `0001.mp3`, `0002.mp3` … In der App unter Einstellungen → „Ton bei Bewegung“
  die Anzahl der Titel eintragen; dort auch Modus (zufällig, nächster, fest), Lautstärke und Pause.

### Bewegungsmelder

| Sensor | SW1 | Kabel |
|---|---|---|
| **SR602** (Standard) | 3V3 | Pinfolge am Modul (−, +, OUT) ist anders als an J4: nach Beschriftung crimpen |
| **HC-SR505** (Alternative) | 5V | Pinfolge (+, OUT, −) wie J4, 1:1 |

- Der Schiebeschalter SW1 wählt die Versorgung an J4. Der Ausgang beider Sensoren liefert in jeder Stellung nur
  3,3 V, eine falsche Stellung schadet also nichts. Die Stellung trotzdem vor dem ersten Einsatz mit dem
  Multimeter an J4 prüfen (Pin 1 gegen GND).
- Der HC-SR505 braucht laut Datenblatt mindestens 4,5 V. Im reinen Akkubetrieb ist +5V spannungslos, dann
  funktioniert er nicht. Für Figuren mit Akku den SR602 nehmen.
- C3 (100 nF) und C4 (10 µF) direkt an J4 stützen die Versorgung und dämpfen Störungen durch das WLAN des XIAO.
  Den Sensor trotzdem nicht direkt neben die Antenne setzen.
- Infrarot geht nicht durch Kunststoff oder Glas: Die Linse muss frei aus der Figur schauen.

## Befestigungslöcher

![Bohrbild](doku/befestigung.png)

4 × Ø 3,2 mm, Lochmitten 4,0 mm von den Kanten, Abstand 42,0 × 62,0 mm. `doku/befestigung.pdf` ist im Maßstab 1:1
(A4 ohne Skalierung drucken), `befestigung.svg` lässt sich direkt ins CAD importieren (Einheit mm).

## Strom

- 5 V an J3 laufen über D1 (SS14) zum 5V-Pin des XIAO. Seeed verlangt diese Diode, weil der 5V-Pin direkt an
  VBUS hängt: Ohne sie würde bei gestecktem USB-Kabel in den Computer zurückgespeist.
- D1 und C1 sitzen unter dem XIAO, ebenso der Spannungsteiler R2/R3/C2 der Akkumessung.
- Die rote Betriebs-LED D2 hängt an 3,3 V (2,2 kΩ, etwa 0,7 mA) und leuchtet bei jeder Stromquelle.
  Mitte bei x 22,6 / y 24,9 mm (von links oben), etwa 3,3 mm unter der XIAO-Kante: Platz für einen Lichtleiter
  Ø 3 mm genau darüber, ohne den XIAO zu streifen (ab v2.1, vorher 2 mm höher).
- Akku: Details im nächsten Abschnitt. Geladen wird der Akku vom XIAO, sobald 5 V an J3 oder USB anliegen.
- Im reinen Akkubetrieb ist +5V spannungslos, die Nase (WS2812B) bleibt dann dunkel und der DFPlayer stumm.
- Lagenaufbau: oben Signale, In1 durchgehende Massefläche, In2 Signale und Masse, unten Signale und Masse.

## Akku anschließen (J5 und J7)

Beide Stecker hängen auf der Platine parallel (BAT+ und GND):

- **J5 AKKU**: hier steckt der LiPo-Akku (1 Zelle, 3,7 V, JST-XH). Am Plus hängt der Spannungsteiler 220k/220k,
  über den der XIAO an D0 die Akkuspannung misst (Akkumessung in der App).
- **J7 XIAO BAT**: Verbindung zum Lader des XIAO.

Warum ein Kabel nötig ist: BAT+ und BAT− sind beim XIAO ESP32-S3 vorhanden, aber nur als kleine Lötpads **mitten auf
der Unterseite** des Moduls, nicht an den 14 Randpins. In die Buchsenleisten gehen nur D0–D10, 5V, GND und 3V3.
Die Mittelpads (BAT+, BAT−, dazu MTDO, MTDI, EN, MTMS, MTCK, D+, D− und das Thermal Pad) haben keine Verbindung
zur Trägerplatine. Der XIAO sitzt außerdem etwa 8,5 mm über der Platine.

So wird es verdrahtet:

1. An BAT+ und BAT− auf der XIAO-Unterseite je eine kurze, dünne Litze anlöten (Polarität nach dem Aufdruck bzw.
   dem Seeed-Pinout prüfen). Am besten, bevor der XIAO in die Buchsenleisten gesteckt wird.
2. Die Litzen zwischen den Buchsenleisten nach außen führen und einen 2-poligen JST-XH-Stecker crimpen:
   BAT+ an Pin 1 (+), BAT− an Pin 2 (−), wie auf der Platine neben J7 beschriftet.
3. Den Stecker in J7 „XIAO-BAT“ stecken, den Akku in J5 „AKKU“.

Damit fließt der Akkustrom J5 → Platine → J7 → XIAO. Ohne Akku bleiben J5 und J7 leer. Wird der Akku direkt an
den XIAO gelötet, läuft die Figur auch, nur ohne Akkumessung.

## Bestücken

![Bestückung](doku/bestueckung.png)

JLCPCB bestückt die ganze Oberseite: Gerber-ZIP hochladen, „PCB Assembly“ wählen, BOM und CPL hochladen. Alle
Einstellungen stehen in [`fertigung/BESTELLEN.md`](fertigung/BESTELLEN.md), ein 1:1-Ausdruck zum Gegenhalten in
`doku/platine_1zu1.pdf`. Widerstände, Kondensatoren, D1 und D2 sind „Basic Parts“. SW1, die XH-Stecker und die
Buchsenleisten sind „Extended Parts“ (einmalige Rüstgebühr je Teilenummer). In der Bestückungsvorschau Pin 1
der Stecker, die Kathoden von D1/D2 und den Hebel von SW1 prüfen (Liste in `BESTELLEN.md`).

| Teil | LCSC | Hinweis |
|---|---|---|
| XH 8-polig stehend SMD (J1, J2) | C146131 | BOOMELE, **Raster 2,54 mm** |
| XH 3-polig stehend SMD (J4, J6) | C146126 | BOOMELE, Raster 2,54 mm |
| XH 2-polig stehend SMD (J3, J5, J7, J8) | C146125 | BOOMELE, Raster 2,54 mm |
| Buchsenleiste 1 × 7, 8,5 mm, SMD (J9, J10) | C46635843 | für den XIAO |
| Buchsenleiste 1 × 8, 5,0 mm, SMD (J11, J12) | C55218892 | für den DFPlayer |

Die SMD-XH-Stecker haben 2,54 mm Raster wie die üblichen „XH2.54“-Kabelsätze. Original-JST-XH hat 2,50 mm; bei
2 und 3 Polen passt beides, beim 8-poligen Display-Stecker passende „XH2.54“-Gehäuse nehmen.

Von Hand bleibt nur: XIAO und DFPlayer aufstecken (beide mit Stiftleisten), Kabel crimpen, Akku-Litzen an den
XIAO löten (siehe oben).

## Befestigung

Vier Schrauben M3 × 10 in Ruthex-Einpresshülsen M3 im gedruckten Teil der Figur. Die Platine hat 3,2-mm-Löcher und
um jedes Loch einen kupferfreien Ring von 6,4 mm Durchmesser auf beiden Seiten (Schraubenkopf oben, Hülse unten).
Die Schraube ragt durch die 1,6 mm dicke Platine etwa 8,4 mm ins Druckteil: Die Bohrung dort muss tiefer sein als die
Hülse lang ist. Durchmesser der Bohrung für die Hülse nach Angabe von Ruthex.

## Noch nicht am echten Board geprüft

- Maße des gelieferten XIAO (AliExpress) gegen die Seeed-Zeichnung: 2,54 mm Raster, 15,24 mm Reihenabstand.
  Vor der Bestellung `doku/platine_1zu1.pdf` ohne Skalierung drucken und das Board darauflegen.
- Pinreihenfolge der Display-Module (siehe oben).
- Lage des 3D-Modells: per Rendering geprüft, nicht gegen echte Buchsenleisten gemessen.
- Reihenabstand des gelieferten DFPlayers (Soll 18,03 mm Pinmitte zu Pinmitte) mit dem Messschieber prüfen.
- Pinfolge und Drehung der SMD-Stecker in der JLCPCB-Vorschau (EasyEDA-Footprints als Vorlage).

## Neu erzeugen

Alles entsteht aus `werkzeug/bauteile.py` (Bauteile, Netze, Lage):

```bash
./bauen.sh /pfad/zu/freerouting.jar    # https://github.com/freerouting/freerouting/releases (getestet: 2.6.0)
```

Das Skript holt die 3D-Modelle (`werkzeug/hole_seeed.sh`, `werkzeug/hole_easyeda.sh`) und erzeugt Bibliothek
(Symbole: `werkzeug/bibliothek.py`, SMD-Footprints: `werkzeug/footprints.py`), Schaltplan und Platine.
Danach prüft es ERC und DRC samt Schaltplanabgleich. Die Leiterbahnen zieht Freerouting, Masseflächen und
Stitching-Vias setzt `werkzeug/routen.py`. Zum Schluss entstehen die Fertigungsdaten und die Ansichten.
Voraussetzungen: KiCad 9 mit Python-Modul `pcbnew`, Java 21 oder neuer, Python-venv (für `easyeda2kicad`).

## Lizenz und Herkunft

- Diese Platine ist Teil von Display-Augen und steht wie das ganze Repository unter der
  **PolyForm Noncommercial License 1.0.0** (<https://polyformproject.org/licenses/noncommercial/1.0.0>, siehe
  `LICENSE` im Hauptordner). Keine kommerzielle Nutzung: kein Verkauf von Platinen, Geräten oder Bausätzen.
- Footprints in `bibliothek/da_traeger.pretty`: eigene Arbeit (`werkzeug/footprints.py`); Padmaße nach den
  Datenblättern bzw. den Landepads im JLCPCB/LCSC-Katalog. Die XIAO-Pinlage (Raster 2,54 mm, Reihen 15,24 mm,
  Umriss) folgt der Seeed-Zeichnung, der Seeed-Footprint selbst wird nicht mehr verwendet.
- 3D-Modell `XIAO-ESP32S3 v2.step`: von Seeed Studio, ohne Lizenzangabe. Deshalb nicht im Repository,
  `werkzeug/hole_seeed.sh` lädt es von files.seeedstudio.com nach `3d/`.
- 3D-Modelle der SMD-Stecker und Buchsenleisten: aus dem EasyEDA/LCSC-Katalog, ohne Lizenzangabe. Nicht im
  Repository, `werkzeug/hole_easyeda.sh` lädt sie mit `easyeda2kicad` nach `3d/`. Sie dienen nur den Ansichten.
- Symbole `XIAO_ESP32S3`, `DFPlayer_Mini` und alle übrigen Teile: eigene Arbeit bzw. KiCad-Standardbibliotheken.
