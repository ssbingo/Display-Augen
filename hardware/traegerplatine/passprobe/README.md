# Passprobe der Trägerplatine v2.1

Druckteil zum Prüfen des Gehäuses, bevor die echte Platine da ist: Platine 1:1 (50 × 70 × 1,6 mm, vier Löcher
Ø 3,2 mm im Abstand 42 × 62 mm, Eckradius 2 mm) mit den Hüllen aller hohen Teile. Damit lassen sich Befestigung
(Ruthex M3), Lichtleiter über D2, Öffnungen für USB-C, Stecker und SD-Karte sowie die Bauhöhe prüfen.

| Datei | Inhalt |
|---|---|
| `da_traeger_v2.1_passprobe.3mf` | Druckprojekt **Creality Print V8** (8.0.0.7721): K2 Plus, Düse 0,4 mm, Creality CR-PETG, 0,20 mm Standard, 3 Wände, 15 % Gitter, ohne Stützen |
| `da_traeger_v2.1_passprobe.stl` | dasselbe Modell für andere Slicer |

Erzeugt mit `python3 werkzeug/passprobe.py passprobe/da_traeger_v2.1_passprobe` (numpy, trimesh, manifold3d);
geprüft durch Slicen mit der Kommandozeile von Creality Print V8 (rund 31 min, 17 g).

## Maße und Annahmen

| Teil | Hülle | Höhe über Platine |
|---|---|---|
| XH-Stecker J1–J8 | Gehäuse und Lötfahnen aus den 3D-Modellen | 8,1 mm (ohne Gegenstecker und Kabel) |
| Buchsenleisten XIAO J9/J10 | aus den 3D-Modellen | 8,5 mm |
| XIAO ESP32-S3 | 21 × 17,8 mm, Platine 1,2 mm, Teile 3,4 mm, auf Stiftleiste mit 2,5 mm Kunststoff | **15,6 mm** |
| USB-C am XIAO | 9 mm breit, 3,2 mm hoch, steht 0,9 mm über die Oberkante der Platine | 12,2–15,4 mm |
| Buchsenleisten DFPlayer J11/J12 | aus den 3D-Modellen | 5,0 mm |
| DFPlayer Mini | 20,32 × 20,32 mm, Platine 1,2 mm, Teile 2,3 mm, auf Stiftleiste mit 2,5 mm Kunststoff | 11,0 mm |
| SW1, D2 | Gehäuse 6,7 × 2,6 × 1,4 mm, LED 0603 (Mitte für den Lichtleiter) | 1,4 / 0,8 mm |

- Unter XIAO und DFPlayer ist das Modell voll gefüllt, damit es ohne Stützen druckt.
- Die Gegenstecker der XH-Stecker mit Kabeln brauchen über den 8,1 mm zusätzlich Platz, ebenso eine gesteckte
  SD-Karte an der Unterkante (DFPlayer) und ein USB-C-Kabel oben.
- Höhen der Module sind Nennmaße; die echten Module (vor allem der DFPlayer-Nachbau) bitte nachmessen.

## Lizenz

PolyForm Noncommercial 1.0.0 – <https://polyformproject.org/licenses/noncommercial/1.0.0> (siehe `LICENSE` im
Hauptordner), keine kommerzielle Nutzung.

Required Notice: Copyright (c) 2026 3DPrint My Idea (https://3dprintmyidea.fr)
