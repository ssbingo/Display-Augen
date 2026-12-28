# Bestellung bei JLCPCB

Alle Dateien in diesem Ordner erzeugt `../bauen.sh` aus `../werkzeug/bauteile.py`. Nicht von Hand ändern.

| Datei | Wofür | Wo hochladen |
|---|---|---|
| `da_traeger_gerber_jlcpcb.zip` | Kupfer (4 Lagen), Lötstopp, Bestückungsdruck, Pastenmaske beider Seiten, Kontur, Bohrdaten (PTH und NPTH getrennt) | „Add gerber file“ |
| `da_traeger_bom_jlcpcb.csv` | Stückliste aller Teile mit LCSC-Nummern | PCB Assembly → „Add BOM File“ |
| `da_traeger_cpl_jlcpcb.csv` | Lage und Drehung der SMD-Teile | PCB Assembly → „Add CPL File“ |

Vor der Bestellung `../doku/platine_1zu1.pdf` **ohne Skalierung** ausdrucken und XIAO, DFPlayer, Stecker und
Schrauben darauflegen. Das Bohrbild der Befestigungslöcher liegt in `../doku/befestigung.pdf`.

## Leiterplatte

| Einstellung | Wert |
|---|---|
| Base Material | FR-4 |
| Layers | 4 |
| Dimension | 50 × 70 mm (wird aus der Gerber-Datei erkannt) |
| PCB Qty | 5 (Mindestmenge) |
| Different Design | 1 |
| Delivery Format | Single PCB |
| PCB Thickness | 1.6 mm |
| PCB Color | beliebig (Grün ist am schnellsten) |
| Surface Finish | LeadFree HASL (oder HASL with lead) |
| Outer Copper Weight | 1 oz |
| Inner Copper Weight | 0.5 oz |
| Impedance Control / Layer Stackup | No / Standard (z. B. JLC04161H-7628) |
| Via Covering | Tented (bei 4 Lagen ggf. „Epoxy Filled & Capped“ angeboten – nicht nötig) |
| Min via hole size/diameter | 0.3 mm / (0.4/0.45 mm) – Platine: 0,35 mm Bohrung, 0,7 mm Durchmesser |
| Board Outline Tolerance | ±0.2 mm (Standard) |
| Mark on PCB | „Remove Mark“ kostet extra; sonst setzt JLCPCB die Auftragsnummer an eine freie Stelle |
| Castellated Holes, Gold Fingers | No |

Die Platine hält die Standardregeln von JLCPCB ein: Leiterbahnen ≥ 0,3 mm, Abstand ≥ 0,2 mm, kleinste Bohrung
0,35 mm (Vias), Befestigungslöcher 3,2 mm ohne Kupfer (NPTH). Lagen: F.Cu Signale, In1.Cu Masse (durchgehend),
In2.Cu Signale/Masse, B.Cu Signale/Masse. Die Gerber-Dateien heißen `-F_Cu`, `-In1_Cu`, `-In2_Cu`, `-B_Cu`; JLCPCB
erkennt die Reihenfolge daran.

## Bestückung (PCB Assembly)

| Einstellung | Wert |
|---|---|
| PCBA Type | Economic (falls für diese Platine nicht angeboten: Standard) |
| Assembly Side | Top Side |
| PCBA Qty | 2 oder 5 (nach Bedarf) |
| Tooling holes | Added by JLCPCB |
| Confirm Parts Placement | Yes (empfohlen: JLCPCB prüft die Drehung vor der Fertigung) |

Bestückt werden 26 Teile (16 Zeilen in der Stückliste): R1–R5, C1–C6, D1, D2, SW1, die Stecker J1–J8 und die
Buchsenleisten J9–J12. Widerstände, Kondensatoren, D1 und D2 sind „Basic Parts“. Sechs Teilenummern sind
„Extended Parts“ mit je etwa 3 $ einmaliger Rüstgebühr pro Auftrag: SW1 (C221841), XH 8/3/2-polig (C146131, C146126,
C146125), Buchsenleisten 1 × 7 (C46635843) und 1 × 8 (C55218892). Vor dem Bestellen den Lagerbestand prüfen
(Stand 2026-12-28: alle vorrätig, C146131 mit etwa 580 Stück am knappsten).

Zum Vergleich: `../doku/bestueckung.png` zeigt alle von JLCPCB bestückten Teile mit Lage und Polarität.

In der Bestückungsvorschau prüfen:

- **D1 (SS14)** und **D2 (LED)**: Kathodenstrich zeigt zur Markierung im Bestückungsdruck.
- **SW1**: Der Schiebehebel zeigt nach unten zum PIR-Stecker, die drei Anschlussbeine nach oben.
- **J1–J8 (XH-Stecker)**: Die Signalbeine liegen auf den Pads zur Platinenmitte hin, die beiden Haltelaschen auf den
  großen Pads außen. Pin 1 mit dem Bestückungsdruck (Pinnamen) vergleichen.
- **J9/J10 (XIAO) und J11/J12 (DFPlayer)**: Buchsenleisten mit wechselseitigen Beinen; die Beine müssen auf den
  Pads liegen.
- Alle anderen Teile (R, C) sind ungepolt.

Falls ein Teil gedreht erscheint, in der Vorschau korrigieren und die Korrektur in `werkzeug/jlcpcb.py`
(`DREHUNG_KORREKTUR`, nach Footprint-Name) eintragen, damit die nächste CPL-Datei stimmt.

## Selbst besorgen (nicht bei JLCPCB)

| Anzahl | Teil |
|---|---|
| 1 | Seeed Studio XIAO ESP32-S3 mit eingelöteten Stiftleisten |
| 1 | DFPlayer Mini (z. B. HW-247A) mit Stiftleisten, microSD-Karte (FAT32), Lautsprecher 8 Ω |
| – | XH-Gehäuse (Raster 2,54 mm) und Crimpkontakte für die Kabel |
| 4 | Schrauben M3 × 10 und Ruthex-Einpresshülsen M3 |

## Lizenz

Display-Augen ist eine nicht-kommerzielle Bearbeitung von GlowEyes (3DPrint My Idea) unter der PolyForm
Noncommercial License 1.0.0: <https://polyformproject.org/licenses/noncommercial/1.0.0>.
Fertigung nur für den privaten Gebrauch; Verkauf von Platinen, Geräten oder Kits nur mit schriftlicher Erlaubnis von
3DPrint My Idea.
