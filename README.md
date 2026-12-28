# GlowEyes

> **Display-Augen: modified version / geänderte Fassung.** This repository is a personal, noncommercial adaptation of
> [GlowEyes](https://github.com/3DPrintMyIdea/GlowEyes) by **3DPrint My Idea** (<https://3dprintmyidea.fr>), for a
> Seeed XIAO ESP32-S3 with two GC9A01 displays. It is not an official GlowEyes release. Original and changes are
> licensed under the [PolyForm Noncommercial License 1.0.0](LICENSE)
> (<https://polyformproject.org/licenses/noncommercial/1.0.0>).
> **Selling devices, kits or prints that include it requires written permission from 3DPrint My Idea.**
>
> Required Notice: Copyright (c) 2026 3DPrint My Idea (https://3dprintmyidea.fr)
>
> **First setup (this fork):** the app is in German by default (English and French selectable). On first power-up
> the eyes show the hotspot name, a password generated for this device and a QR code to join. The setup page opens
> by itself: pick your WiFi (2.4 GHz), enter its password, and the result is shown with the new address. Afterwards the
> hotspot switches off and only comes back if home WiFi stays unreachable for 5 minutes. The original fixed password
> `gloweyes` is no longer used.
>
> **Figures:** not limited to the reindeer. Each device has a figure profile (eye position: sides or front; eyelid
> colour) set live in the app or in Home Assistant; the app shows a neutral face in the figure's colours.
> Optional eyebrows with changing expressions and blinking on larger gaze changes (switch "Eyebrows" in the app or in
> Home Assistant).
>
> **Sound on motion:** with a DFPlayer Mini on the carrier PCB (serial line on D7), the figure plays a track from the
> SD card (`/mp3/0001.mp3`, `0002.mp3` …) when the motion sensor triggers, never outside the schedule. Mode random,
> next or fixed track, volume, pause and number of tracks are set in the app or in Home Assistant; off by default.
> When the track starts the figure can wink, roll its eyes, nod or pick one at random (gesture with sound).
>
> **Eye roll and nod:** two more buttons next to blink and wink (also Home Assistant buttons) make the eyes roll over
> the top or nod.
>
> **ioBroker:** a switch “ioBroker topics” (app, Home Assistant) makes the device also publish every value as a plain,
> writable MQTT topic `gloweyes/<id>/io/<key>`, which the ioBroker `mqtt` adapter turns into data points. Off by default;
> topic list in [docs/IOBROKER.md](docs/IOBROKER.md).
>
> **Carrier PCB:** a 50 × 70 mm, 4-layer, all-SMD KiCad board for the XIAO ESP32-S3 and a DFPlayer Mini with
> XH connectors for both displays, power, nose, PIR, battery and speaker is in `hardware/traegerplatine/` (German documentation, JLCPCB-ready).
>
> Changes in this fork are marked `// DA:` in the original files or live in `src/da_*` files.
> Releases of this repository contain only this modified firmware. The original description follows.

![GlowEyes](docs/banniere.png)

Animated eyes for 3D-printed creatures (starting with a reindeer, more to come): two round GC9A01 screens (240×240), an optional WS2812B LED in the nose, an ESP32 and a USB power bank in the head, and a phone web app over the creature's own WiFi hotspot. No app to install, no cloud.

**Made by [3DPrint My Idea](https://3dprintmyidea.fr)**, a 3D printing workshop in the Vosges (France). If you like it, follow and like [3DPrint My Idea on MakerWorld](https://makerworld.com/en/@3DPrintMyIDea): it is what keeps new creatures coming.

GlowEyes helped you? You can buy the workshop a coffee: it funds test screens and the next creatures.

[![Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/3dprintmyidea)

**👉 Build guide: [English](docs/GUIDE.md) · [Français](docs/GUIDE_FR.md)** (parts, wiring, flashing from the browser, the app, fitting the eyes)

*Français plus bas.*

## Features

- **Three eye styles**: realistic (textured iris, cornea highlights, rounded eyelids), manga (big glossy iris) and chibi (dark sparkly eyes). Happy « ^ ^ » eyes and a heart on the wink in the manga and chibi styles.
- **Creatures**: side eyes (reindeer, mirrored gaze towards the nose). The name is set in the app.
- **Lifelike gaze**: saccades and micro-saccades, breathing pupil, single and double blinks, three moods (calm, normal, lively).
- **8 iris colours** (brown, hazel, green, blue, grey, violet, pink, gold), any custom colour, or a slowly cycling **rainbow**.
- **Glowing nose**: colour, brightness, effects (steady, pulse, blink, flicker, rainbow).
- **GlowEyes web app** (FR/EN): join the `GlowEyes` WiFi, the page opens by itself (captive portal, or http://192.168.4.1).
- **Schedule**: up to 6 time slots with week days and time zone. Time comes from the internet (home WiFi) or from the phone. Between slots, the creature deep-sleeps when nothing can reach it.
- **Home Assistant**: home WiFi and MQTT are set in the app; MQTT discovery creates lights, buttons, selects, numbers, a schedule switch and a firmware update entity.
- **Online updates** from this repository's GitHub releases (app or Home Assistant), or upload a `.bin` from the browser.

## Boards

| PlatformIO env | Board | Notes |
|---|---|---|
| `supermini` | ESP32-S3 Super Mini or any ESP32-S3 | recommended, fastest |
| `xiao_c3` | Seeed XIAO ESP32-C3 | single core, about 25 frames/s, smooth |
| `xiao_s3` | Seeed XIAO ESP32-S3 | as fast as the Super Mini |
| `esp32` | classic ESP32 DevKit (WROOM) | frame drawn in bands (less RAM), larger board |

Designed to run from a **USB power bank** (power bank mode on by default, so it never switches itself off).

Pins, screen rotation, mirroring and hotspot name/password are in [`src/config.h`](src/config.h). Change `PA_MDP` (hotspot password) before you build.

## Build and flash

```
pip install platformio
pio run -e xiao_c3 -t upload
```

Or flash the `…-<board>-complete.bin` file of a [release](../../releases/latest) at address `0x0` from your browser with [Espressif's web tool](https://espressif.github.io/esptool-js/) (step by step in the [build guide](docs/GUIDE.md#3-flashing-the-board)).

On first power-up each screen shows a green arrow and the letter L (left) or R (right), G / D in French, both until the app has been opened once: adjust `ROTATION_G/D`, `SENS_G/D` and `PIN_CS_G/D` if needed.

## Releases

Each release holds, per board:

- `gloweyes-<board>-complete.bin`: **first flash of a new board**, at address `0x0` (bootloader, partitions and program).
- `gloweyes-<board>.bin`: program only, for online updates from the app. Not for a new board.

Plus `gloweyes.json` (version and notes, checked once a day by each creature).

## Credits

Designed for the *Rentier 75cm NoAMS* reindeer by O.HA 3D on MakerWorld. The reindeer model itself is **not** part of this repository: get it from its author and respect its licence. Firmware by 3DPrint My Idea.

---

## En français

Yeux animés pour créatures imprimées en 3D (un renne pour commencer, d'autres à venir) : deux écrans ronds GC9A01, une LED WS2812B facultative dans le nez, un ESP32 et une batterie externe USB dans la tête, et une appli web sur le téléphone par le WiFi de la créature (« GlowEyes »). Rien à installer, aucun cloud.

**👉 [Guide de montage en français](docs/GUIDE_FR.md)** : matériel, câblage, installation du programme depuis le navigateur, appli, intégration des yeux.

GlowEyes vous a servi ? Vous pouvez [offrir un café à l'atelier sur Ko-fi](https://ko-fi.com/3dprintmyidea) : il finance les écrans de test et les prochaines créatures.

L'appli règle le nom de la créature, les yeux (8 teintes, couleur libre ou arc-en-ciel, style réaliste, manga ou chibi, caractère du regard), le nez, la programmation horaire, le WiFi maison et Home Assistant (MQTT, découverte automatique), et installe les mises à jour publiées ici. Cartes : ESP32-S3 Super Mini (conseillée), XIAO ESP32-C3, XIAO ESP32-S3, ESP32 classique. Réglages de câblage dans `src/config.h`.

## License

From v1.7 on, GlowEyes is released under the [PolyForm Noncommercial License 1.0.0](LICENSE): free for personal, hobby, educational and other noncommercial use. **Selling devices, kits or prints that include GlowEyes requires written permission** from 3DPrint My Idea (https://3dprintmyidea.fr). Releases up to v1.6.1 remain under the MIT licence they were published with.

À partir de la v1.7, GlowEyes est sous licence [PolyForm Noncommercial 1.0.0](LICENSE) : usage personnel, loisir, éducatif et non commercial libre. **Vendre des objets, kits ou impressions qui intègrent GlowEyes demande l'accord écrit** de 3DPrint My Idea (https://3dprintmyidea.fr). Les versions jusqu'à la v1.6.1 restent sous la licence MIT avec laquelle elles ont été publiées.
