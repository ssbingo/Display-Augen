// Display-Augen: ioBroker-Themen über MQTT. Eingebunden von main.cpp nach da_ton_web.h.
// Neben den JSON-Themen für Home Assistant sendet das Gerät, wenn eingeschaltet, jeden Wert einzeln und lesbar auf
//   <BASE>/io/<schlüssel>   (retained, z. B. gloweyes/a1b2c3/io/eyes_brightness = 200)
// Der ioBroker-Adapter „mqtt“ (Broker oder Client) bzw. „mqtt-client“ legt daraus von selbst Datenpunkte an.
// Schreiben auf dasselbe Thema steuert das Gerät; das Gerät sendet danach den tatsächlichen Wert zurück (Bestätigung).
// Das eigene Echo wird am Wert erkannt und übergangen. Knöpfe (blink, wink, roll, nod, sound_play, update_install)
// stehen auf false, true löst aus. Auswahlwerte (eyes_effect, character …) nehmen den Namen oder die Nummer.
// Schlüssel sind englisch (ioBroker-Regel für Objekt-IDs).
//   JSON  POST /iobroker {"an": bool}   MQTT switch „ioBroker-Themen“ (<BASE>/iobroker/set ON|OFF), Status in /etat → iobroker
// NVS: da_iob (Standard aus)
#pragma once

enum : uint8_t {
  IO_EYES_ON, IO_EYES_BRI, IO_EYES_COL, IO_EYES_EFF, IO_NOSE_ON, IO_NOSE_BRI, IO_NOSE_COL, IO_NOSE_EFF,
  IO_CHAR, IO_STYLE, IO_SCHED, IO_POS, IO_LID, IO_BROWS, IO_BLINK, IO_WINK, IO_ROLL, IO_NOD,
  IO_MOTION, IO_BATTERY, IO_PIR_ON, IO_AKKU_ON,
  IO_SND_ON, IO_SND_GES, IO_SND_MODE, IO_SND_VOL, IO_SND_PAUSE, IO_SND_TRACK, IO_SND_TRACKS, IO_SND_PLAY,
  IO_VERSION, IO_UPD, IO_UPD_INST, IO_N
};
static const char* const DA_IO_KEY[IO_N] = {
  "eyes_on", "eyes_brightness", "eyes_color", "eyes_effect", "nose_on", "nose_brightness", "nose_color", "nose_effect",
  "character", "style", "schedule", "eye_position", "lid_color", "eyebrows", "blink", "wink", "roll", "nod",
  "motion", "battery", "motion_sensor_enabled", "battery_measurement_enabled",
  "sound_enabled", "sound_gesture", "sound_mode", "sound_volume", "sound_pause", "sound_track", "sound_tracks", "sound_play",
  "version", "update_available", "update_install"
};
static const char DA_IO_NEU[] = "\x01";                               // „noch nicht gesendet“: beim nächsten Durchlauf senden
static String daIoAlt[IO_N];                                           // zuletzt gesendeter Wert je Schlüssel
static String daIoBat;                                                 // Akkuspannung, alle 30 s gemessen
static bool daIoAn = false;
static uint32_t daIoT = 0, daIoBatT = 0;

void daIoCharger(Preferences& p) { daIoAn = p.getBool("da_iob", false); }

static String daIoB(bool b) { return b ? "true" : "false"; }
static String daIoHex(uint8_t r, uint8_t g, uint8_t b) { char h[8]; snprintf(h, sizeof h, "#%02x%02x%02x", r, g, b); return h; }
static bool daIoWahr(const String& v) { return v == "true" || v == "ON" || v == "on" || v == "1"; }

static bool daIoWert(uint8_t k, String& v) {                          // false: Wert gibt es (gerade) nicht
  if (k >= IO_SND_ON && k <= IO_SND_PLAY && !daTonMoeglich()) return false;
  uint8_t c[3];
  switch (k) {
    case IO_EYES_ON: v = daIoB(E.yeuxOn); break;
    case IO_EYES_BRI: v = String(E.lum); break;
    case IO_EYES_COL: if (teinteIdx == TEINTE_ARC) return false;      // Regenbogen: Farbe wechselt ständig, nicht senden
                      couleurYeux(c); v = daIoHex(c[0], c[1], c[2]); break;
    case IO_EYES_EFF: v = teinteIdx >= 0 ? TEINTE_NOM[teinteIdx] : teinteIdx == TEINTE_ARC ? "arc-en-ciel" : "personnalisée"; break;
    case IO_NOSE_ON: v = daIoB(N.on); break;
    case IO_NOSE_BRI: v = String(N.lum); break;
    case IO_NOSE_COL: v = daIoHex(N.r, N.g, N.b); break;
    case IO_NOSE_EFF: v = NEZ_EFFETS[N.effet]; break;
    case IO_CHAR: v = CARACTERES[A.caractere].nom; break;
    case IO_STYLE: v = STYLES[A.style]; break;
    case IO_SCHED: v = daIoB(P.actif); break;
    case IO_POS: v = DA_STELLUNG[daFig.face]; break;
    case IO_LID: v = daIoHex(daFig.paup[0], daFig.paup[1], daFig.paup[2]); break;
    case IO_BROWS: v = daIoB(daFig.brauen); break;
    case IO_BLINK: case IO_WINK: case IO_ROLL: case IO_NOD: case IO_SND_PLAY: case IO_UPD_INST: v = "false"; break;
    case IO_MOTION:
#if PIN_PIR >= 0
      if (!daPirAktiv()) return false;
      v = daIoB(digitalRead(PIN_PIR)); break;
#else
      return false;
#endif
    case IO_BATTERY: if (!daAkkuAktiv() || !daIoBat.length()) return false; v = daIoBat; break;
    case IO_PIR_ON: if (!daPirMoeglich()) return false; v = daIoB(daSens.pir); break;
    case IO_AKKU_ON: if (!daAkkuMoeglich()) return false; v = daIoB(daSens.akku); break;
    case IO_SND_ON: v = daIoB(daTon.an); break;
    case IO_SND_GES: v = DA_TON_GESTE[daTon.geste]; break;
    case IO_SND_MODE: v = DA_TON_MODUS[daTon.modus]; break;
    case IO_SND_VOL: v = String(daTon.vol); break;
    case IO_SND_PAUSE: v = String(daTon.pause); break;
    case IO_SND_TRACK: v = String(daTon.titel); break;
    case IO_SND_TRACKS: v = String(daTon.anzahl); break;
    case IO_VERSION: v = VERSION_RENNE; break;
    case IO_UPD: v = daIoB(majDisponible()); break;
    default: return false;
  }
  return true;
}

static void daIoSetzen(uint8_t k, const String& v) {                  // Befehl aus ioBroker, über die gemeinsamen commande…-Funktionen
  JsonDocument d; const bool b = daIoWahr(v); const int n = v.toInt(); const bool zahl = v.length() && isDigit(v[0]);
  uint8_t c[3];
  switch (k) {
    case IO_EYES_ON: d["state"] = b ? "ON" : "OFF"; commandeYeux(d.as<JsonVariantConst>()); break;
    case IO_EYES_BRI: d["brightness"] = n; commandeYeux(d.as<JsonVariantConst>()); break;
    case IO_EYES_COL: if (!daHex(v.c_str(), c)) break;
                      d["color"]["r"] = c[0]; d["color"]["g"] = c[1]; d["color"]["b"] = c[2]; commandeYeux(d.as<JsonVariantConst>()); break;
    case IO_EYES_EFF: if (zahl && n < NB_TEINTES) d["effect"] = TEINTE_NOM[n]; else d["effect"] = v; commandeYeux(d.as<JsonVariantConst>()); break;
    case IO_NOSE_ON: d["state"] = b ? "ON" : "OFF"; commandeNez(d.as<JsonVariantConst>()); break;
    case IO_NOSE_BRI: d["brightness"] = n; commandeNez(d.as<JsonVariantConst>()); break;
    case IO_NOSE_COL: if (!daHex(v.c_str(), c)) break;
                      d["color"]["r"] = c[0]; d["color"]["g"] = c[1]; d["color"]["b"] = c[2]; commandeNez(d.as<JsonVariantConst>()); break;
    case IO_NOSE_EFF: if (zahl && n < NB_NEZ_EFFETS) d["effect"] = NEZ_EFFETS[n]; else d["effect"] = v; commandeNez(d.as<JsonVariantConst>()); break;
    case IO_CHAR: if (zahl) d["caractere"] = n; else d["caractere"] = v; commandeAnim(d.as<JsonVariantConst>()); break;
    case IO_STYLE: if (zahl) d["style"] = n; else d["style"] = v; commandeAnim(d.as<JsonVariantConst>()); break;
    case IO_SCHED: d["actif"] = b; commandeProg(d.as<JsonVariantConst>()); break;
    case IO_POS: if (zahl) d["face"] = n == 1; else d["stellung"] = v; daCommandeFigure(d.as<JsonVariantConst>()); break;
    case IO_LID: d["paup"] = v; daCommandeFigure(d.as<JsonVariantConst>()); break;
    case IO_BROWS: d["brauen"] = b; daCommandeFigure(d.as<JsonVariantConst>()); break;
    case IO_BLINK: if (b) cligner(); break;
    case IO_WINK: if (b) clinDoeil(); break;
    case IO_ROLL: if (b) daAugenRollen(); break;
    case IO_NOD: if (b) daAugenNicken(); break;
    case IO_PIR_ON: d["pir"] = b; daCommandeSensoren(d.as<JsonVariantConst>()); break;
    case IO_AKKU_ON: d["akku"] = b; daCommandeSensoren(d.as<JsonVariantConst>()); break;
    case IO_SND_ON: d["an"] = b; daCommandeTon(d.as<JsonVariantConst>()); break;
    case IO_SND_GES: if (zahl) d["geste"] = n; else d["geste"] = v; daCommandeTon(d.as<JsonVariantConst>()); break;
    case IO_SND_MODE: if (zahl) d["modus"] = n; else d["modus"] = v; daCommandeTon(d.as<JsonVariantConst>()); break;
    case IO_SND_VOL: d["vol"] = n; daCommandeTon(d.as<JsonVariantConst>()); break;
    case IO_SND_PAUSE: d["pause"] = n; daCommandeTon(d.as<JsonVariantConst>()); break;
    case IO_SND_TRACK: d["titel"] = n; daCommandeTon(d.as<JsonVariantConst>()); break;
    case IO_SND_TRACKS: d["anzahl"] = n; daCommandeTon(d.as<JsonVariantConst>()); break;
    case IO_SND_PLAY: if (b) { d["test"] = true; daCommandeTon(d.as<JsonVariantConst>()); } break;
    case IO_UPD_INST: if (b) majDemander(); break;
    default: break;                                                    // nur lesbar (motion, battery, version, update_available)
  }
}

static void daIoSenden() {                                             // nur geänderte Werte senden
  for (uint8_t k = 0; k < IO_N; k++) {
    String v; if (!daIoWert(k, v) || v == daIoAlt[k]) continue;
    if (mqtt.publish((BASE + "/io/" + DA_IO_KEY[k]).c_str(), v.c_str(), true)) daIoAlt[k] = v;
  }
}

static void daIoEtat() { if (mqtt.connected()) mqtt.publish((BASE + "/iobroker").c_str(), daIoAn ? "ON" : "OFF", true); }

void daIoAnnoncer() {                                                  // nach jeder MQTT-Verbindung (reseau.h)
  { JsonDocument d; appareil(d, "ioBroker-Themen", "iobroker");
    d["cmd_t"] = BASE + "/iobroker/set"; d["stat_t"] = BASE + "/iobroker"; d["icon"] = "mdi:home-automation"; d["ent_cat"] = "config";
    annoncer("switch", "iobroker", d); }
  mqtt.subscribe((BASE + "/iobroker/set").c_str());
  daIoEtat();
  if (!daIoAn) return;
  for (auto& a : daIoAlt) a = DA_IO_NEU;
  daIoBatT = 0; daIoBat = daAkkuAktiv() ? String(vbat_mV() / 1000.f, 2) : "";
  daIoSenden();                                                        // erst die aktuellen Werte, dann abonnieren:
  mqtt.subscribe((BASE + "/io/+").c_str());                            // so kommen nur sie als retained zurück, kein alter Befehl
}

void daCommandeIo(JsonVariantConst d) {
  if (!d["an"].is<bool>() || d["an"].as<bool>() == daIoAn) { daIoEtat(); return; }
  daIoAn = d["an"]; prefs.putBool("da_iob", daIoAn);
  if (!mqtt.connected()) return;
  if (daIoAn) { daIoAnnoncer(); return; }
  mqtt.unsubscribe((BASE + "/io/+").c_str());
  for (uint8_t k = 0; k < IO_N; k++) { mqtt.publish((BASE + "/io/" + DA_IO_KEY[k]).c_str(), "", true); daIoAlt[k] = ""; }   // retained löschen
  daIoEtat();
}

bool daIoRecu(const String& sujet, const String& v) {                 // true: Nachricht war für ioBroker
  if (sujet == BASE + "/iobroker/set") { JsonDocument d; d["an"] = daIoWahr(v); daCommandeIo(d.as<JsonVariantConst>()); return true; }
  const String a = BASE + "/io/";
  if (!sujet.startsWith(a)) return false;
  if (!daIoAn) return true;
  const String cle = sujet.substring(a.length());
  for (uint8_t k = 0; k < IO_N; k++) {
    if (cle != DA_IO_KEY[k]) continue;
    if (v == daIoAlt[k] || !v.length()) return true;                   // eigenes Echo oder gelöschtes Thema
    daIoAlt[k] = DA_IO_NEU;                                            // Bestätigung erzwingen, auch wenn sich nichts ändert
    daIoSetzen(k, v);
    return true;
  }
  return true;
}

void daIoBoucle() {                                                    // in loop(): alle 0,5 s geänderte Werte senden
  if (!daIoAn || !mqtt.connected()) return;
  const uint32_t t = millis();
  if (t - daIoT < 500) return;
  daIoT = t;
  if (daAkkuAktiv() && (daIoBatT == 0 || t - daIoBatT > 30000)) { daIoBatT = t; daIoBat = String(vbat_mV() / 1000.f, 2); }
  daIoSenden();
}
