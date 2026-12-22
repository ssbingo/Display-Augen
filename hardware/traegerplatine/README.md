# Trägerplatine für XIAO ESP32-S3 (Display-Augen)

Platine 50 × 50 mm, zweilagig, 1,6 mm, vier M3-Löcher in den Ecken (4 mm vom Rand). Der Seeed Studio XIAO ESP32-S3
wird auf zwei Buchsenleisten gesteckt, alle Anschlüsse sind steckbar (JST-XH, Raster 2,5 mm). Die SMD-Bauteile
bestückt JLCPCB, Buchsenleisten und Stecker werden von Hand gelötet.

![Oberseite](doku/platine_top.png)

| Datei | Inhalt |
|---|---|
| `da_traeger.kicad_pro/_sch/_pcb` | KiCad-9-Projekt |
| `fertigung/da_traeger_gerber_jlcpcb.zip` | Gerber- und Bohrdaten |
| `fertigung/da_traeger_bom_jlcpcb.csv` | Stückliste mit LCSC-Nummern (JLCPCB „Basic Parts“) |
| `fertigung/da_traeger_cpl_jlcpcb.csv` | Bestückungsliste (Positionen, Drehung) |
| `doku/` | Schaltplan als PDF, Ansichten oben, unten, seitlich, Bohrbild der Befestigungslöcher (`befestigung.png/.pdf/.svg`), Bestückungszeichnung (`bestueckung.png`), 1:1-Ausdruck (`platine_1zu1.pdf`) |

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

Die Pinnamen stehen neben den Display-Steckern auf beiden Seiten der Platine, die der kleinen Stecker auf der
Rückseite. Die Reihenfolge an J1/J2 folgt der Beschriftung der GC9A01-Module (VCC GND SCL SDA DC CS RST BLK).
Vor dem Crimpen mit dem eigenen Display vergleichen: Manche Module haben eine andere Reihenfolge.

Belegung wie in `src/config.h` (Block `CARTE_XIAO_S3`): SCK D8, MOSI D10, DC D3, RST D4, CS D1/D2, BLK D5,
Nase D6, PIR D9, Akkumessung D0. Der PIR liegt auf D9 (GPIO8), weil nur GPIO0–21 den ESP32-S3 aus dem
Tiefschlaf wecken können (D7 = GPIO44 kann das nicht). Bewegungsmelder und Akkumessung sind in der Firmware
eingebaut (`PIN_PIR` 8, `PIN_VBAT` 1 in `src/da_config.h`) und werden in der App unter Einstellungen → Sensoren
oder in Home Assistant eingeschaltet, Standard ist aus.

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

4 × Ø 3,2 mm, Lochmitten 4,0 mm von den Kanten, Abstand 42,0 × 42,0 mm. `doku/befestigung.pdf` ist im Maßstab 1:1
(A4 ohne Skalierung drucken), `befestigung.svg` lässt sich direkt ins CAD importieren (Einheit mm).

## Strom

- 5 V an J3 laufen über D1 (SS14) zum 5V-Pin des XIAO. Seeed verlangt diese Diode, weil der 5V-Pin direkt an
  VBUS hängt: Ohne sie würde bei gestecktem USB-Kabel in den Computer zurückgespeist.
- Die rote Betriebs-LED D2 hängt an 3,3 V (2,2 kΩ, etwa 0,7 mA) und leuchtet bei jeder Stromquelle.
- Akku: Details im nächsten Abschnitt. Geladen wird der Akku vom XIAO, sobald 5 V an J3 oder USB anliegen.
- Im reinen Akkubetrieb ist +5V spannungslos, die Nase (WS2812B) bleibt dann dunkel.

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
3. Den Stecker in J7 „XIAO BAT“ stecken, den Akku in J5 „AKKU“.

Damit fließt der Akkustrom J5 → Platine → J7 → XIAO. Ohne Akku bleiben J5 und J7 leer. Wird der Akku direkt an
den XIAO gelötet, läuft die Figur auch, nur ohne Akkumessung.

## Bestücken

![Bestückung](doku/bestueckung.png)

JLCPCB (SMD-Bestückung oben): Gerber-ZIP hochladen, „PCB Assembly“ wählen, BOM und CPL hochladen. Alle
Einstellungen stehen in [`fertigung/BESTELLEN.md`](fertigung/BESTELLEN.md), ein 1:1-Ausdruck zum Gegenhalten in
`doku/platine_1zu1.pdf`. In der
Bestückungsvorschau prüfen, dass der Kathodenstrich von D1 (SS14) und D2 (LED) zur Markierung im Bestückungsdruck
zeigt. JLCPCB dreht manche Bauformen anders als KiCad. SW1 (C&K PCM12SMTR, LCSC C221841) ist kein „Basic Part“:
JLCPCB berechnet dafür einmalig eine Rüstgebühr für „Extended Parts“. In der Vorschau prüfen, dass der Hebel zum
PIR-Stecker hin zeigt.

Von Hand löten:

| Anzahl | Teil |
|---|---|
| 2 | Buchsenleiste 1 × 7, 2,54 mm, 8,5 mm hoch (für den XIAO, Reihenabstand 15,24 mm) |
| 2 | JST B8B-XH-A (8-polig, stehend) |
| 2 | JST B3B-XH-A (3-polig, stehend) |
| 3 | JST B2B-XH-A (2-polig, stehend) |

Tipp: Den XIAO mit Stiftleisten in die Buchsenleisten stecken und erst dann die Buchsenleisten einlöten, dann stehen
sie gerade.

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

## Neu erzeugen

Alles entsteht aus `werkzeug/bauteile.py` (Bauteile, Netze, Lage):

```bash
./bauen.sh /pfad/zu/freerouting.jar    # https://github.com/freerouting/freerouting/releases (getestet: 2.6.0)
```

Das Skript holt die Seeed-Dateien (`werkzeug/hole_seeed.sh`) und erzeugt Bibliothek, Schaltplan und Platine.
Danach prüft es ERC und DRC samt Schaltplanabgleich. Die Leiterbahnen zieht Freerouting, Masseflächen und
Stitching-Vias setzt `werkzeug/routen.py`. Zum Schluss entstehen die Fertigungsdaten und die Ansichten.
Voraussetzungen: KiCad 9 mit Python-Modul `pcbnew`, Java 21 oder neuer.

## Lizenz und Herkunft

- Diese Platine ist Teil von Display-Augen und steht wie das ganze Repository unter der
  **PolyForm Noncommercial License 1.0.0** (<https://polyformproject.org/licenses/noncommercial/1.0.0>, siehe
  `LICENSE` im Hauptordner). Keine kommerzielle Nutzung: kein Verkauf von Platinen, Geräten oder Bausätzen.
- XIAO-Footprint `bibliothek/Seeed_Studio_XIAO_Series.pretty/XIAO-ESP32-S3-DIP.kicad_mod`: Seeed Studio,
  [OPL_Kicad_Library](https://github.com/Seeed-Studio/OPL_Kicad_Library) (Commit `b0035c51`), Lizenz
  **CC BY-SA 4.0**. Angepasst: SMD-Zusatzpads und Verweise auf fremde 3D-Modelle entfernt, Bauteilart
  Durchsteckmontage, eigenes 3D-Modell. Die angepasste Datei steht ebenfalls unter CC BY-SA 4.0.
- 3D-Modell `XIAO-ESP32S3 v2.step`: von Seeed Studio, ohne Lizenzangabe. Deshalb nicht im Repository,
  `werkzeug/hole_seeed.sh` lädt es von files.seeedstudio.com nach `3d/`.
- Symbol `XIAO_ESP32S3` und alle übrigen Teile: eigene Arbeit bzw. KiCad-Standardbibliotheken.
