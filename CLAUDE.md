# Display-Augen – Regelwerk

Eigene Anpassung der GlowEyes-Firmware (Upstream: <https://github.com/3DPrintMyIdea/GlowEyes>, Remote `upstream`,
geklont bei v1.9; eigenes Repo: <https://github.com/ssbingo/Display-Augen>, Remote `origin`). Zwei animierte Augen auf runden GC9A01-Displays, gesteuert von einem ESP32.

## Hardware (verbindlich)

- Board: **Seeed XIAO ESP32-S3** → PlatformIO-Env **`xiao_s3`** (nie `supermini` als Default annehmen).
- Displays: 2× IPS 1,28" GC9A01, 240×240, SPI, 8 Pins (VCC, GND, SCL, SDA, DC, CS, RST, BLK).
- Pinbelegung steht in `src/config.h` im Block `CARTE_XIAO_S3`. Pin-Änderungen nur dort.
- Flash-/PSRAM-Größe des AliExpress-Boards ist noch nicht verifiziert: vor Nutzung von PSRAM oder 8-MB-Partitionen prüfen.

## Bauen und Flashen

```bash
pio run -e xiao_s3                 # bauen
pio run -e xiao_s3 -t upload       # per USB-C flashen
pio device monitor                 # serielles Log (115200)
```

Vor jedem Commit muss `pio run -e xiao_s3` fehlerfrei durchlaufen. Andere Envs nur bauen, wenn der Upstream-Merge sie betrifft.

## Lizenz und Credit-Sperren (nicht verhandelbar)

- Ab v1.7 gilt **PolyForm Noncommercial 1.0.0**: privat/hobby frei, Verkauf von Geräten/Kits nur mit schriftlicher Erlaubnis
  von 3DPrint My Idea. `LICENSE` und die Zeile `Required Notice:` bleiben unverändert erhalten.
- Diese Stellen sind absichtlich build-gesperrt und werden **nicht** entfernt, umgangen oder verändert:
  `src/credits.h` (Hash-Check), Logo-Hash in `src/main.cpp`, Footer-Check in `src/web.h` und `outils_build/page_gz.py`.
- Eigene Hinweise (z. B. „angepasst von …“) dürfen ergänzt werden, ohne die Original-Mention zu ändern.
- **Jede Weitergabe** (öffentliches Repo, Release, Binary, Datei an Dritte) enthält die Lizenzbedingungen oder deren URL
  <https://polyformproject.org/licenses/noncommercial/1.0.0> **und** die Zeile `Required Notice:` wörtlich.
  Releases: `LICENSE` als Asset und beides in den Release-Notizen (erledigt `.github/workflows/release.yml`).
- Eigene Änderungen stehen unter derselben Lizenz; nichts davon wird unter einer freieren Lizenz (MIT o. ä.) veröffentlicht.
- Der Hinweisblock oben im `README.md` (geänderte Fassung, keine offizielle Version, nur nicht-kommerziell) bleibt erhalten.
- Keine kommerzielle Nutzung: kein Verkauf von Geräten, Kits, Drucken oder Firmware, keine Auftragsarbeit damit –
  ohne schriftliche Erlaubnis von 3DPrint My Idea. Bei Zweifel nachfragen statt annehmen.
- Das Fork darf nicht als offizielles GlowEyes auftreten (Repo-Name, Release-Titel, Beschreibung).
- Das Rentier-Modell (O.HA 3D, MakerWorld) ist nicht Teil des Repos und wird nicht hinzugefügt.

## Code-Regeln

- Upstream ist französisch (yeux = Augen, nez = Nase, paupière = Lid, teinte = Farbton, plage = Zeitfenster).
  Bestehende Bezeichner nicht umbenennen – das macht Upstream-Merges unmöglich.
- Eigene Erweiterungen möglichst in **eigene Dateien** (Präfix `da_`, z. B. `src/da_<feature>.h`) mit kleinen Hooks
  in `main.cpp` / `web.h` / `reseau.h`. Jede Änderung an Upstream-Dateien mit `// DA:` kommentieren.
- Eigene Einstellungen als `#define` in `src/da_config.h`, nicht verstreut. Die Datei wird am **Anfang** von `config.h`
  eingebunden; ein Wert, den sie überschreibt, bekommt in `config.h` ein `#ifndef … #endif` mit `// DA:`.
- Render-Pfad (`calculerBande`, `kawaii.h`) ist performancekritisch (IRAM, Ganzzahl-Arithmetik, `-O3`):
  dort keine Float-Rechnungen pro Pixel, kein `Serial`, keine Allokationen. FPS im seriellen Log vorher/nachher vergleichen.
- Neue Steuerbefehle immer **beidseitig**: HTTP-Route in `web.h` und MQTT-Entität in `reseau.h`, gemeinsame Logik in einer
  `commande…`-Funktion (Muster: `commandes.h`).
- Neue persistente Einstellungen in NVS (`prefs`, Namespace `renne`); Schlüssel ≤ 15 Zeichen, Präfix `da_`.
- `src/secrets.h` (WLAN/MQTT) wird nie committet.

## Sprache und Texte

- Die Web-App ist **standardmäßig Deutsch**; Englisch und Französisch sind über die Sprachwahl wählbar
  (`localStorage 'lang'`, Wörterbücher `T_DE`/`T_EN`/`T_FR` in `src/page_web.h`). Die Handysprache entscheidet nicht.
- Jeder neue Text in App oder auf den Displays kommt in **allen drei Sprachen** (de, en, fr); die Schlüsselmengen der
  Wörterbücher müssen gleich bleiben.
- Gerätesprache `langue`: 0 unbekannt, 1 fr, 2 en, 3 de (für Testbild und Texte auf den Augen).
- Die Augen kommen in **alle möglichen Figuren**, nicht nur ins Rentier: neue Texte neutral formulieren (Gerätename oder
  „die Figur / the figure / la figurine“), im Deutschen „Figur“ statt „Kreatur“. Die Rentier-/Hasen-Profile des Originals
  sind nur Beispiele.

## Figurenprofil (src/da_figure.h, src/da_figure_web.h)

- Statt fester Kreaturen (Rentier, Hase) hat jedes Gerät ein Profil: **Augenstellung** (`face`: seitlich = rechtes Auge
  gespiegelt, Blick zur Nase; vorne = gleicher Blick) und **Lidfarbe** (`paup`, Lidrand = 69 % davon). NVS: `da_fig_face`,
  `da_fig_paup`; ohne Eintrag werden die Werte der alten Kreatur übernommen.
- Befehle: `POST /figure`, MQTT select „Augenstellung“ und text „Lidfarbe“; Status in `/etat` → `figure`.
- Die App zeigt ein neutrales Gesicht (`logoFig`) in Lid-, Augen- und Nasenfarbe; Texte nennen den Gerätenamen.
- Neue figurenbezogene Eigenschaften gehören in dieses Profil, nicht in eine neue feste Figurenliste.
- **Augenbrauen & Mimik** (`brauen`, NVS `da_fig_brauen`, Standard aus; App-Schalter, MQTT switch „Augenbrauen“):
  Logik in `src/da_mimik.h`. Ausdrücke neutral/froh/besorgt/skeptisch/verträumt (Tabelle `DaExpr`), Brauen folgen
  dem Blick, Lid sitzt mit Brauen etwas tiefer. Blinzeln beim Blickwechsel: `daProbaClignSaccade()` (große Sprünge 75 %).
  Unterschiedliche Lider/Brauen links und rechts zwingen zum getrennten Zeichnen beider Augen (FPS prüfen).
  `DA_BRAUE_INNEN_G` (Richtung des inneren Brauenendes bei Augen vorne) ist noch an echter Hardware zu prüfen.
- Werkzeuge ohne Hardware: `outils_da/vorschau/vorschau.sh` (echter Zeichencode auf dem PC → PNG),
  `outils_da/test_app/test_app.sh` (App gegen nachgebautes Gerät, Chromium + playwright-core). Bei Änderungen am
  Zeichnen bzw. an der App laufen lassen.
- App-Simulator zum Ausprobieren im Browser (Artefakt „Display-Augen App-Simulator“, privat):
  `python3 outils_da/simulator/bauen.py <ziel.html>` setzt die echte App aus `page_web.h` mit einem simulierten Gerät
  (`geraet.js`, beantwortet alle Routen wie die Firmware), Augen-Vorschau und Testfällen (`sim.js`, `sim.css`) zusammen.
  Neue Routen oder `/etat`-Felder dort nachziehen. Die Seite trägt Lizenz-URL und `Required Notice:`.

## WLAN-Einrichtung (src/da_wlan.h)

- Erste Einrichtung über den eigenen Hotspot; Passwort pro Gerät, zufällig erzeugt, im NVS (`da_pa_mdp`), auf den Augen
  mit QR-Code angezeigt. Nie aus MAC/Chip-ID ableiten (MAC wird offen gesendet).
- Heim-WLAN verbunden → Hotspot aus; Heim-WLAN 5 min weg → Hotspot als Notfall wieder an.

## Sensoren (src/da_sensoren.h, src/da_sensoren_web.h)

- Bewegungsmelder (PIR) und Akkumessung sind eingebaut, aber **standardmäßig aus** und in der App (Einstellungen →
  Sensoren) bzw. per MQTT-Switch „Bewegungsmelder“/„Akkumessung“ schaltbar. NVS `da_pir`, `da_akku`;
  Befehl `POST /sensoren {pir, akku}`; Status in `/etat` → `sensoren` (mit `pir_pin`/`akku_pin`, −1 = nicht vorgesehen,
  dann blendet die App den Schalter aus). „Passage“/„Batterie“ werden in Home Assistant nur angemeldet, solange an.
- XIAO S3: `PIN_PIR` 8 (D9), `PIN_VBAT` 1 (D0) in `src/da_config.h`. Der PIR muss auf GPIO0–21 liegen, sonst weckt er
  den ESP32-S3 nicht aus dem Tiefschlaf (D7 = GPIO44 geht nicht).

## Trägerplatine (hardware/traegerplatine)

- KiCad 9, **v2.1: 50 × 70 mm, 4 Lagen** (In1 = durchgehende GND-Ebene), **so weit wie möglich SMD**: alle Teile
  bestückt JLCPCB mit LCSC-Nummer, auch die XH-Stecker (stehend SMD, BOOMELE, Raster 2,54 mm) und die SMD-Buchsenleisten.
  XIAO (J9/J10, 1×7, 8,5 mm) und DFPlayer Mini (J11/J12, 1×8, 5,0 mm, Reihen 18,03 mm, SD-Schlitz zur Unterkante)
  werden nur aufgesteckt; ihre Symbole U1/U2 stehen nur im Schaltplan. Status-LED fest an 3,3 V.
  Befestigung M3 × 10 in Ruthex-Einpresshülsen, kupferfreier Ring um die Löcher (Abstand 42 × 62 mm).
- Footprints sind eigene Arbeit (`werkzeug/footprints.py`, Maße aus Datenblatt/LCSC); Ursprung und Ausrichtung wie
  bei EasyEDA, damit die JLCPCB-Drehung passt. 3D-Modelle (Seeed, EasyEDA) ohne Lizenz → nur lokal in `3d/`.
- Einzige Quelle ist `werkzeug/bauteile.py`; alles andere erzeugt `./bauen.sh <freerouting.jar>` neu und prüft ERC/DRC
  mit Schaltplanabgleich. Nicht von Hand in den generierten KiCad-Dateien ändern.
- Die STEP-Modelle (Seeed, EasyEDA) haben keine Lizenzangabe und werden nicht committet (`3d/` in `.gitignore`).
- Pinbelegung muss zu `src/config.h` (Block `CARTE_XIAO_S3`) passen.
- Bewegungsmelder: **SR602** (Standard, 3,3 V) und als Alternative **HC-SR505** (5 V), umschaltbar mit Schiebeschalter
  SW1 (C&K PCM12SMTR, Extended Part) an J4, dazu C3/C4 gegen WLAN-Störungen. In Doku und App nur diese beiden nennen.

## Ton bei Bewegung (src/da_ton.h, src/da_ton_web.h)

- DFPlayer Mini an `PIN_TON` (XIAO S3: 44 = D7, nur TX, 9600 Baud, 1 kΩ in Reihe auf der Platine). Der ESP sendet nur,
  Antworten des Players werden nicht gelesen; darum trägt der Nutzer die **Anzahl Titel** selbst ein.
- SD-Karte: Ordner `mp3` mit `0001.mp3`, `0002.mp3` … (Befehl 0x12). Lautstärke wird vor jedem Titel gesendet.
- Auslösung beim Anstieg des Bewegungsmelders (auch beim Aufwachen durch ihn); **Ruhezeit nach Zeitplan**
  (`programmeVoulu() == 0` → still), Pause zwischen zwei Tönen. Testknopf spielt immer.
- Einstellungen (Standard): an/aus (aus), Modus zufällig/nächster/fest (zufällig), fester Titel (1), Lautstärke 0–30 (20),
  Pause 0–600 s (30), Anzahl Titel (1), **Geste beim Ton** keine/zwinkern/Augen rollen/nicken/zufällig (zwinkern) beim Start
  des Titels, wichtig für sprechende Figuren wie den Schneemann. NVS `da_ton`, `da_ton_mod`, `da_ton_nr`, `da_ton_vol`,
  `da_ton_pau`, `da_ton_anz`, `da_ton_ges` (ohne Eintrag aus dem alten `da_ton_zw` übernommen).
- Befehl `POST /ton {an, modus, titel, vol, pause, anzahl, geste, test}` (`zwinkern: bool` wird noch verstanden);
  `/etat` → `ton` (mit `geste`, `geste_n`, `pin`, −1 = keine Karte in der App); MQTT switch „Ton bei Bewegung“,
  select „Ton-Modus“ und „Geste beim Ton“ (ersetzt den alten switch `ton_zw`), numbers, button „Ton abspielen“.
- Befehle an den DFPlayer ohne `delay()` (Schrittfolge in `daTonBoucle`), damit der Render-Pfad nicht stockt.

## Augenrollen und Nicken (src/da_rollen.h)

- `daAugenRollen()`: Blick zur Seite, im Bogen über oben auf die andere Seite, zurück zur Mitte (1,4 s); `daRollenBoucle(t)`
  läuft in `loop()` direkt nach `majRegard2()` und überschreibt nur `E.gx`/`E.gy` (kein Render-Pfad).
- Auslöser: App-Knopf „Augen rollen“ neben Blinzeln/Zwinkern (`POST /rollen`), MQTT button „Augen rollen“ (`<BASE>/rollen`),
  Geste beim Ton.
- `daAugenNicken()`: Blick zweimal nach unten und hoch (1 s); App-Knopf „Nicken“ (`POST /nicken`), MQTT button „Nicken“
  (`<BASE>/nicken`) und Geste beim Ton. Gesten-Nummern bleiben fest
  (0 keine, 1 zwinkern, 2 rollen, 3 zufällig, 4 nicken); die Anzeigereihenfolge steht in `DA_GESTE_REIHE`.

## ioBroker (src/da_iobroker.h, docs/IOBROKER.md)

- Schalter „ioBroker-Themen“ (Standard aus, NVS `da_iob`; App-Karte „Home Assistant · ioBroker“, `POST /iobroker {an}`,
  MQTT switch „ioBroker-Themen“ `<BASE>/iobroker/set`; `/etat` → `iobroker`; `/etat` → `id` = MAC-Ende als feste Geräte-ID für den Adapter). An: jeder Wert zusätzlich als Klartext,
  retained auf `<BASE>/io/<key>`; Schreiben auf dasselbe Thema steuert, das Gerät bestätigt mit dem echten Wert.
  Eigenes Echo wird am Wert erkannt (`daIoAlt`). Beim Verbinden erst senden, dann `io/+` abonnieren (keine alten Befehle).
- Schlüssel englisch (ioBroker-Regel); Liste `DA_IO_KEY`. Neue Einstellungen/Befehle dort und in `docs/IOBROKER.md` nachziehen.
- Werte alle 0,5 s verglichen, nur Änderungen gesendet; Ausschalten löscht die retained Themen.
- Eigener Adapter **ioBroker.display-eyes** (Name englisch, ioBroker-Regel): <https://github.com/ssbingo/ioBroker.display-eyes>,
  lokal `~/ioBroker.display-eyes`, **MIT**, Ziel offizielles ioBroker-Repository. Fragt `GET /etat` ab, Befehle über die
  POST-Routen; Objekt-ID = `/etat` → `id`. Neue Routen oder `/etat`-Felder dort in `lib/definitions.js` nachziehen.
  Es gelten die globalen ioBroker-Regeln (offizielle Review-Anweisungen, 11 Sprachen, Repochecker).

## Updates und Upstream

- **Online-Update** kommt aus dem eigenen Repo `ssbingo/Display-Augen` (öffentlich, sonst kann das Gerät die Releases
  nicht laden): `DEPOT_GITHUB` in `src/da_config.h`. Nie wieder auf Upstream zeigen lassen.
- Eigene Versionsnummer: `<upstream>-da.<n>` (z. B. `1.9-da.1`), Default in `src/da_config.h` mitziehen.
- Release: `git tag -a v1.9-da.<n> -m "Notizen" && git push origin v1.9-da.<n>` → `.github/workflows/release.yml` baut
  `xiao_s3` und veröffentlicht `gloweyes.json`, `gloweyes-xiao_s3.bin`, `gloweyes-xiao_s3-complete.bin`.
- Remotes: `origin` = eigenes Repo, `upstream` = 3DPrintMyIdea/GlowEyes.
- Upstream-Stand holen: `git fetch upstream && git log HEAD..upstream/main --oneline`, dann gezielt mergen; Konflikte in
  `config.h`/`main.cpp` bevorzugt durch Verschieben eigener Teile in `da_*`-Dateien lösen.

## Arbeitsweise

- Jede Änderung auf eigenem Branch mit Pull Request; **Claude merged seine PRs selbst** (`gh pr merge <n> --merge`),
  sobald `pio run -e xiao_s3` und die passenden Tests grün sind. Releases (Tags) nur auf Anweisung.
- Kommunikation mit dem Nutzer auf Deutsch; Code-Kommentare in eigenen Dateien auf Deutsch.
- Neue Hardware-Fakten oder Entscheidungen des Nutzers ins Gedächtnis übernehmen und dieses Regelwerk aktualisieren,
  wenn der Nutzer eine neue Regel festlegt.
