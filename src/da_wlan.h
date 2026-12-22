// Display-Augen: Einrichtung über den eigenen Hotspot, danach Heim-WLAN; Hotspot nur noch als Notfall.
// Eingebunden von main.cpp nach reseau.h (vor web.h). Hooks: web.h (Passwort, /etat), main.cpp loop().
//
// Ablauf
//   - Kein Heim-WLAN eingerichtet: Hotspot an (Name = Gerätename, Passwort pro Gerät). Solange kein Handy verbunden ist,
//     zeigen die Augen Name + Passwort (links) und einen QR-Code zum Verbinden (rechts).
//   - Heim-WLAN verbunden: Hotspot aus, nach DA_PA_AUS_LEER_S ohne Handy am Hotspot, spätestens nach DA_PA_AUS_MAX_S
//     (Zeit, um in der App das Ergebnis zu sehen).
//   - Heim-WLAN DA_NOTFALL_S lang nicht erreichbar: Hotspot wieder an (Notfall), Augen zeigen wieder die Zugangsdaten.
//
// Hotspot-Passwort: beim ersten Start zufällig erzeugt (esp_random, echter Zufall bei aktivem Funk), im NVS gespeichert
// (bleibt bei Updates). Nicht aus Chip-ID/MAC abgeleitet: die MAC sendet der Hotspot offen aus, der Rechenweg wäre
// im öffentlichen Repo nachlesbar.
#pragma once

#ifndef DA_PA_AUS_LEER_S
#define DA_PA_AUS_LEER_S   30      // Heim-WLAN verbunden, kein Handy am Hotspot: Hotspot aus nach … s
#endif
#ifndef DA_PA_AUS_MAX_S
#define DA_PA_AUS_MAX_S    120     // Heim-WLAN verbunden, Handy noch am Hotspot: Hotspot spätestens aus nach … s
#endif
#ifndef DA_NOTFALL_S
#define DA_NOTFALL_S       300     // Heim-WLAN so lange weg: Hotspot wieder an
#endif

bool paActif();                    // web.h
void paDemarrer();
void paArreter();
int paClients();

static String daPaMdp;
static uint32_t daTStaOk = 0, daTStaPerdu = 0;   // seit wann verbunden / getrennt (0 = nicht)
static bool daNotfall = false;                   // Hotspot wegen verlorenem Heim-WLAN an
static uint8_t daEchecs = 0, daRaison = 0;       // fehlgeschlagene Verbindungsversuche seit der letzten Verbindung, letzter Grund
static bool daEvtOk = false;

// ------------------------------------------------------------------ Hotspot-Passwort pro Gerät
const char* daMotDePassePA() {
  if (daPaMdp.length() >= 8) return daPaMdp.c_str();
  daPaMdp = prefs.getString("da_pa_mdp", "");
  if (daPaMdp.length() < 8) {
    static const char ZEICHEN[] = "abcdefghijkmnpqrstuvwxyz23456789";   // 32 Zeichen, ohne l/o/0/1 (verwechselbar)
    daPaMdp = "";
    for (int i = 0; i < 10; i++) daPaMdp += ZEICHEN[esp_random() & 31];
    prefs.putString("da_pa_mdp", daPaMdp);
    Serial.println("Hotspot-Passwort neu erzeugt");
  }
  return daPaMdp.c_str();
}

// ------------------------------------------------------------------ Verbindungsfehler des Heim-WLANs
static void daSurEvenement(arduino_event_id_t e, arduino_event_info_t info) {
  if (e == ARDUINO_EVENT_WIFI_STA_GOT_IP) { daEchecs = 0; daRaison = 0; }
  else if (e == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
    const uint8_t r = info.wifi_sta_disconnected.reason;
    if (r == WIFI_REASON_ASSOC_LEAVE) return;                         // selbst getrennt (Pause, Neustart)
    daRaison = r; if (daEchecs < 255) daEchecs++;
  }
}

// "aucun" kein WLAN eingerichtet, "ok" verbunden, "connexion" Versuch läuft,
// "mdp" Passwort falsch, "reseau" Netz nicht gefunden, "echec" andere Ursache
static const char* daEtatSta() {
  if (!reseauConfigure()) return "aucun";
  if (reseauConnecte()) return "ok";
  if (daEchecs < 2) return "connexion";
  switch (daRaison) {
    case WIFI_REASON_AUTH_FAIL: case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT: case WIFI_REASON_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_AUTH_EXPIRE: case WIFI_REASON_MIC_FAILURE: return "mdp";
    case WIFI_REASON_NO_AP_FOUND: case WIFI_REASON_NO_AP_FOUND_W_COMPATIBLE_SECURITY:
    case WIFI_REASON_NO_AP_FOUND_IN_AUTHMODE_THRESHOLD: case WIFI_REASON_NO_AP_FOUND_IN_RSSI_THRESHOLD: return "reseau";
    default: return "echec";
  }
}

// /etat → "da": {"sta": …, "raison": n, "pa": bool, "pa_arret_s": Sekunden bis Hotspot aus (-1 = bleibt an)}
void daRemplirEtat(JsonObject d) {
  d["sta"] = daEtatSta(); d["raison"] = daRaison; d["pa"] = paActif();
  int32_t s = -1;
  if (paActif() && daTStaOk) {
    const uint32_t ecoule = (millis() - daTStaOk) / 1000;
    s = max<int32_t>(0, (int32_t)(paClients() ? DA_PA_AUS_MAX_S : DA_PA_AUS_LEER_S) - (int32_t)ecoule);
  }
  d["pa_arret_s"] = s;
}

// ------------------------------------------------------------------ Hotspot an/aus
void daWlanBoucle() {
  if (!daEvtOk) { daEvtOk = true; WiFi.onEvent(daSurEvenement); }
  if (!reseauConfigure()) { daTStaOk = daTStaPerdu = 0; daNotfall = false; return; }   // Einrichtung: Hotspot bleibt an
  const uint32_t t = millis();
  if (reseauConnecte()) {
    if (!daTStaOk) daTStaOk = t | 1;
    daTStaPerdu = 0; daNotfall = false;
    const uint32_t d = t - daTStaOk;
    if (paActif() && ((paClients() == 0 && d > DA_PA_AUS_LEER_S * 1000UL) || d > DA_PA_AUS_MAX_S * 1000UL)) {
      Serial.println("Heim-WLAN verbunden: Hotspot aus");
      paArreter();
    }
  } else {
    daTStaOk = 0;
    if (!daTStaPerdu) daTStaPerdu = t | 1;
    if (t - daTStaPerdu > DA_NOTFALL_S * 1000UL) {
      if (!daNotfall) Serial.println("Heim-WLAN nicht erreichbar: Hotspot als Notfall");
      daNotfall = true;
      if (!paActif()) paDemarrer();
    }
  }
}

// ------------------------------------------------------------------ Zugangsdaten auf den Augen
static void daQrEchapper(String& s, const char* t) {         // WIFI:-QR-Code: \ ; , : " maskieren
  for (; *t; t++) { if (strchr("\\;,:\"", *t)) s += '\\'; s += *t; }
}

static void daDessinerAcces() {
  communFin();                                               // Augen-Bild (DMA, Spiegelung) beenden
  const int L = langue == 1 ? 1 : langue == 3 ? 2 : 0;     // Texte: 0 en, 1 fr, 2 de
  static const char* const NOM[3] = {"Name", "Nom", "Name"};
  static const char* const MDP[3] = {"Password", "Mot de passe", "Passwort"};
  static const char* const QR[3] = {"or scan QR  >", "ou QR code  >", "oder QR-Code  >"};
  LGFX_Device* g = &ecranG; LGFX_Device* d = &ecranD;
  g->startWrite(); g->fillScreen(TFT_BLACK);
  g->setTextDatum(textdatum_t::middle_center);
  g->setFont(&fonts::FreeSansBold12pt7b); g->setTextColor(0xFE8B); g->drawString("WiFi", 120, 46);
  g->setFont(&fonts::Font2); g->setTextColor(0x9CF3); g->drawString(NOM[L], 120, 78);
  g->setFont(&fonts::FreeSans12pt7b); g->setTextColor(TFT_WHITE); g->drawString(nomAppareil(), 120, 100);
  g->setFont(&fonts::Font2); g->setTextColor(0x9CF3); g->drawString(MDP[L], 120, 136);
  g->setFont(&fonts::FreeMonoBold12pt7b); g->setTextColor(TFT_WHITE); g->drawString(daMotDePassePA(), 120, 160);
  g->setFont(&fonts::Font2); g->setTextColor(0x9CF3); g->drawString(QR[L], 120, 196);
  g->endWrite();
  String qr = "WIFI:T:WPA;S:"; daQrEchapper(qr, nomAppareil()); qr += ";P:"; daQrEchapper(qr, daMotDePassePA()); qr += ";;";
  d->startWrite(); d->fillScreen(TFT_BLACK); d->qrcode(qr.c_str(), 40, 40, 160, 1, true); d->endWrite();
}

// true: Augen zeigen die Zugangsdaten (Augen-Animation aussetzen). Aufruf in loop() vor dem Zeichnen der Augen.
bool daEcranAcces() {
  static bool affiche = false;
  static String quoi;
  const bool voulu = yeuxVisibles() && paActif() && paClients() == 0 && !reseauConnecte()
                     && (!reseauConfigure() || daNotfall);
  if (!voulu) { affiche = false; return false; }
  const String jetzt = String(nomAppareil()) + "|" + daMotDePassePA() + "|" + langue;
  if (!affiche || jetzt != quoi) { daDessinerAcces(); affiche = true; quoi = jetzt; }
  return true;
}
