# ioBroker (MQTT topics) – Display-Augen

*Display-Augen is a modified, non-official version of GlowEyes by 3DPrint My Idea, for non-commercial use only
(PolyForm Noncommercial 1.0.0, <https://polyformproject.org/licenses/noncommercial/1.0.0>).*

For full integration with proper objects, roles and translations use the ioBroker adapter
**display-eyes** (<https://github.com/ssbingo/ioBroker.display-eyes>). The MQTT topics below are an alternative
without an extra adapter, and they report motion instantly.

Besides the Home Assistant discovery (JSON topics), the device can publish every value as a plain MQTT topic.
ioBroker's `mqtt` adapter (as broker or as client) or the `mqtt-client` adapter creates readable and writable
data points from them; no extra adapter is needed.

## Switching it on

1. In the app: *Settings → Home Assistant · ioBroker*: enter the MQTT broker (e.g. the ioBroker `mqtt` adapter in
   broker mode, port 1883), user and password, *Save*.
2. Switch on **ioBroker topics** in the same card (or the Home Assistant switch “ioBroker-Themen”,
   or publish `ON` to `gloweyes/<id>/iobroker/set`). The setting is stored on the device (default: off).
3. In ioBroker the data points appear under `mqtt.0.gloweyes.<id>.io.*` (`<id>` = last 6 hex digits of the MAC).
   With the adapter in client mode, subscribe to `gloweyes/#`.

Switching it off deletes the retained topics again.

## How it works

- Every value lives on `gloweyes/<id>/io/<key>` as retained plain text (`true`/`false`, numbers, names, `#rrggbb`).
- Writing a new value to the same topic controls the device; the device then publishes the value it really uses
  (acknowledge, e.g. clamped brightness). The device recognises its own echo by the value and ignores it.
- **Buttons** (`blink`, `wink`, `roll`, `nod`, `sound_play`, `update_install`) read `false`; write `true` to trigger.
- **Selections** accept the name or the number (0, 1, …).
- Values are checked every 0.5 s; the battery voltage every 30 s. In rainbow mode `eyes_color` is not published.
- Device availability: `gloweyes/<id>/dispo` = `online` / `offline`.

## Topics

| Key | Type | Values | Writable |
|---|---|---|---|
| `eyes_on` | boolean | `true` / `false` | yes |
| `eyes_brightness` | number | 8–255 | yes |
| `eyes_color` | string | `#rrggbb` | yes |
| `eyes_effect` | string | eye tint name (`brun`, `bleu`, …), `arc-en-ciel` (rainbow), `personnalisée` (custom colour) | yes |
| `nose_on` | boolean | | yes |
| `nose_brightness` | number | 1–255 | yes |
| `nose_color` | string | `#rrggbb` | yes |
| `nose_effect` | string | `fixe`, `pulsation`, `clignote`, `scintille`, `arc-en-ciel` (0–4) | yes |
| `character` | string | `calme`, `normal`, `vif` (0–2) | yes |
| `style` | string | `réaliste`, `manga`, `chibi` (0–2) | yes |
| `schedule` | boolean | schedule active | yes |
| `eye_position` | string | `seitlich` (side, 0), `vorne` (front, 1) | yes |
| `lid_color` | string | `#rrggbb` | yes |
| `eyebrows` | boolean | | yes |
| `blink`, `wink`, `roll`, `nod` | button | write `true` | yes |
| `motion` | boolean | motion sensor output (only while the motion sensor is on) | no |
| `battery` | number | volts (only while battery measurement is on) | no |
| `motion_sensor_enabled` | boolean | | yes |
| `battery_measurement_enabled` | boolean | | yes |
| `sound_enabled` | boolean | sound on motion (boards with DFPlayer) | yes |
| `sound_gesture` | string | `keine`, `zwinkern`, `Augen rollen`, `zufällig`, `nicken` (0–4) | yes |
| `sound_mode` | string | `zufällig` (random), `nächster` (next), `fest` (fixed) (0–2) | yes |
| `sound_volume` | number | 0–30 | yes |
| `sound_pause` | number | 0–600 s | yes |
| `sound_track` | number | fixed track 1–255 | yes |
| `sound_tracks` | number | number of tracks on the SD card 1–255 | yes |
| `sound_play` | button | write `true` | yes |
| `version` | string | firmware version | no |
| `update_available` | boolean | newer release on GitHub | no |
| `update_install` | button | write `true` to install the online update | yes |

Value names are the device's internal names (French/German from the original firmware) and are kept so the
same names work in the app, Home Assistant and ioBroker.

## Auf Deutsch (kurz)

Schalter **ioBroker-Themen** in der App (Einstellungen → Home Assistant · ioBroker) einschalten. Das Gerät sendet dann
jeden Wert einzeln auf `gloweyes/<id>/io/<schlüssel>`; der ioBroker-Adapter `mqtt` legt daraus Datenpunkte an
(`mqtt.0.gloweyes.<id>.io.*`). Schreiben auf denselben Datenpunkt steuert die Figur, Knöpfe mit `true` auslösen.
