# Bestellung bei JLCPCB

Alle Dateien in diesem Ordner erzeugt `../bauen.sh` aus `../werkzeug/bauteile.py`. Nicht von Hand ändern.

| Datei | Wofür | Wo hochladen |
|---|---|---|
| `da_traeger_gerber_jlcpcb.zip` | Kupfer, Lötstopp, Bestückungsdruck, Pastenmaske beider Seiten, Kontur, Bohrdaten (PTH und NPTH getrennt) | „Add gerber file“ |
| `da_traeger_bom_jlcpcb.csv` | Stückliste der SMD-Teile mit LCSC-Nummern | PCB Assembly → „Add BOM File“ |
| `da_traeger_cpl_jlcpcb.csv` | Lage und Drehung der SMD-Teile | PCB Assembly → „Add CPL File“ |

Vor der Bestellung `../doku/platine_1zu1.pdf` **ohne Skalierung** ausdrucken (A4 quer) und XIAO, Stecker und
Schrauben darauflegen. Das Bohrbild der Befestigungslöcher liegt in `../doku/befestigung.pdf`.

## Leiterplatte

| Einstellung | Wert |
|---|---|
| Base Material | FR-4 |
| Layers | 2 |
| Dimension | 50 × 50 mm (wird aus der Gerber-Datei erkannt) |
| PCB Qty | 5 (Mindestmenge) |
| Different Design | 1 |
| Delivery Format | Single PCB |
| PCB Thickness | 1.6 mm |
| PCB Color | beliebig (Grün ist am schnellsten) |
| Surface Finish | LeadFree HASL (oder HASL with lead) |
| Outer Copper Weight | 1 oz |
| Via Covering | Tented |
| Min via hole size/diameter | 0.3 mm / (0.4/0.45 mm) – Platine: 0,35 mm Bohrung, 0,7 mm Durchmesser |
| Board Outline Tolerance | ±0.2 mm (Standard) |
| Mark on PCB | „Remove Mark“ kostet extra; sonst setzt JLCPCB die Auftragsnummer an eine freie Stelle |
| Castellated Holes, Gold Fingers, Impedance | No |

Die Platine hält die Standardregeln von JLCPCB ein: Leiterbahnen ≥ 0,3 mm, Abstand ≥ 0,2 mm, kleinste Bohrung
0,35 mm (Vias), Befestigungslöcher 3,2 mm ohne Kupfer (NPTH).

## Bestückung (PCB Assembly)

| Einstellung | Wert |
|---|---|
| PCBA Type | Economic |
| Assembly Side | Top Side |
| PCBA Qty | 2 oder 5 (nach Bedarf) |
| Tooling holes | Added by JLCPCB |
| Confirm Parts Placement | Yes (empfohlen: JLCPCB prüft die Drehung vor der Fertigung) |

Bestückt werden 11 Teile (9 Zeilen in der Stückliste): R1–R4, C1–C4, D1, D2 und SW1. Bis auf SW1 sind alle „Basic Parts“.
SW1 (C&K PCM12SMTR, C221841) ist ein „Extended Part“ und kostet einmalig etwa 3 $ Rüstgebühr pro Auftrag.

Zum Vergleich: `../doku/bestueckung.png` zeigt alle von JLCPCB bestückten Teile mit Lage und Polarität.

In der Bestückungsvorschau prüfen:

- **D1 (SS14)** und **D2 (LED)**: Kathodenstrich zeigt zur Markierung im Bestückungsdruck.
- **SW1**: Der Schiebehebel zeigt nach unten zum PIR-Stecker, die drei Anschlussbeine nach oben.
- Alle anderen Teile (R, C) sind ungepolt.

Falls ein Teil gedreht erscheint, in der Vorschau korrigieren und die Korrektur in `werkzeug/jlcpcb.py`
(`DREHUNG_KORREKTUR`, nach Footprint-Name) eintragen, damit die nächste CPL-Datei stimmt.

## Selbst löten (nicht bei JLCPCB)

| Anzahl | Teil |
|---|---|
| 2 | Buchsenleiste 1 × 7, 2,54 mm, 8,5 mm hoch (für den XIAO) |
| 2 | JST B8B-XH-A (8-polig, stehend) – Displays |
| 2 | JST B3B-XH-A (3-polig, stehend) – Nase, PIR |
| 3 | JST B2B-XH-A (2-polig, stehend) – 5 V, Akku, XIAO-BAT |

Dazu passende XH-Gehäuse und Crimpkontakte für die Kabel sowie 4 × M3 × 10 und 4 Ruthex-Einpresshülsen M3.

## Lizenz

Display-Augen ist eine nicht-kommerzielle Bearbeitung von GlowEyes (3DPrint My Idea) unter der PolyForm
Noncommercial License 1.0.0: <https://polyformproject.org/licenses/noncommercial/1.0.0>.
Fertigung nur für den privaten Gebrauch; Verkauf von Platinen, Geräten oder Kits nur mit schriftlicher Erlaubnis von
3DPrint My Idea.
