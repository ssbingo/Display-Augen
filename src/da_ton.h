// Display-Augen: Ton bei Bewegung über einen DFPlayer Mini (YX5200/MH2024K) auf der Trägerplatine.
// Der ESP32 sendet nur (eine Leitung, PIN_TON → 1 kΩ → RX des DFPlayers, 9600 Baud 8N1); Antworten des Players
// werden nicht gelesen. Darum trägt der Nutzer die Zahl der Titel auf der SD-Karte selbst ein.
// SD-Karte: Ordner /mp3 mit 0001.mp3, 0002.mp3, … (Befehl 0x12 spielt /mp3/<nnnn>.mp3).
// Ausgelöst wird beim Anstieg des Bewegungsmelders (auch beim Aufwachen durch ihn), nur wenn „Ton bei Bewegung“ an
// ist, der Zeitplan die Figur nicht gerade ausgeschaltet hat und die Pause seit dem letzten Ton um ist.
// Beim Start des Titels macht die Figur eine Geste (wie beim Losreden): keine, zwinkern, Augen rollen, nicken oder zufällig eins davon.
// NVS: da_ton, da_ton_mod, da_ton_nr, da_ton_vol, da_ton_pau, da_ton_anz, da_ton_ges (früher da_ton_zw).
// Eingebunden in main.cpp nach da_rollen.h.
#pragma once
#include <Preferences.h>

#ifndef PIN_TON
#define PIN_TON -1                                                     // Platine ohne DFPlayer
#endif

enum : uint8_t { DA_TON_ZUFALL = 0, DA_TON_NAECHSTER = 1, DA_TON_FEST = 2, DA_TON_MODI = 3 };
static const char* const DA_TON_MODUS[DA_TON_MODI] = {"zufällig", "nächster", "fest"};   // Home-Assistant-Select
// Nummern bleiben fest (NVS da_ton_ges): Nicken kam nach „zufällig“ dazu und bekommt die 4.
enum : uint8_t { DA_GESTE_KEINE = 0, DA_GESTE_ZWINKERN = 1, DA_GESTE_ROLLEN = 2, DA_GESTE_ZUFALL = 3, DA_GESTE_NICKEN = 4, DA_GESTEN = 5 };
static const char* const DA_TON_GESTE[DA_GESTEN] = {"keine", "zwinkern", "Augen rollen", "zufällig", "nicken"};
static const uint8_t DA_GESTE_REIHE[DA_GESTEN] = {0, 1, 2, 4, 3};      // Anzeigereihenfolge (App, Home Assistant)

struct DaTon {
  bool an = false;                                                     // Standard aus, wie Bewegungsmelder und Akku
  uint8_t modus = DA_TON_ZUFALL;
  uint8_t titel = 1;                                                   // fester Titel (1–255)
  uint8_t vol = 20;                                                    // 0–30, Stufen des DFPlayers
  uint16_t pause = 30;                                                 // Sekunden zwischen zwei Auslösungen (0–600)
  uint8_t anzahl = 1;                                                  // Titel auf der SD-Karte (1–255)
  uint8_t geste = DA_GESTE_ZWINKERN;                                   // Geste beim Start des Titels
};
static DaTon daTon;
RTC_DATA_ATTR static uint8_t daTonLetzter = 0;                         // zuletzt gespielt, übersteht den Tiefschlaf
static uint32_t daTonZuletzt = 0;                                      // millis() des letzten Tons, 0 = noch keiner
static uint32_t daTonFaellig = 0;                                      // nächster Befehl ab diesem Zeitpunkt
static uint8_t daTonSchritt = 0;                                       // 0 nichts, 1 Lautstärke senden, 2 Titel senden
static uint8_t daTonNaechsterTitel = 0;

inline bool daTonMoeglich() { return PIN_TON >= 0; }
inline bool daTonAktiv() { return daTonMoeglich() && daTon.an; }

static void daTonBegrenzen() {
  daTon.modus = min<uint8_t>(daTon.modus, DA_TON_MODI - 1);
  daTon.titel = max<uint8_t>(daTon.titel, 1); daTon.anzahl = max<uint8_t>(daTon.anzahl, 1);
  daTon.geste = min<uint8_t>(daTon.geste, DA_GESTEN - 1);
  daTon.vol = min<uint8_t>(daTon.vol, 30); daTon.pause = min<uint16_t>(daTon.pause, 600);
}

inline void daTonCharger(Preferences& p) {
  daTon.an = p.getBool("da_ton", false);
  daTon.modus = p.getUChar("da_ton_mod", DA_TON_ZUFALL);
  daTon.titel = p.getUChar("da_ton_nr", 1);
  daTon.vol = p.getUChar("da_ton_vol", 20);
  daTon.pause = p.getUShort("da_ton_pau", 30);
  daTon.anzahl = p.getUChar("da_ton_anz", 1);
  daTon.geste = p.isKey("da_ton_ges") ? p.getUChar("da_ton_ges", DA_GESTE_ZWINKERN)
              : (p.getBool("da_ton_zw", true) ? DA_GESTE_ZWINKERN : DA_GESTE_KEINE);   // alte Einstellung übernehmen
  daTonBegrenzen();
}

inline void daTonSauver(Preferences& p) {
  p.putBool("da_ton", daTon.an); p.putUChar("da_ton_mod", daTon.modus); p.putUChar("da_ton_nr", daTon.titel);
  p.putUChar("da_ton_vol", daTon.vol); p.putUShort("da_ton_pau", daTon.pause); p.putUChar("da_ton_anz", daTon.anzahl);
  p.putUChar("da_ton_ges", daTon.geste);
}

// ------------------------------------------------------------------ DFPlayer-Protokoll
// 7E FF 06 <cmd> 00 <hi> <lo> <Prüfsumme hi> <lo> EF, Prüfsumme = -(FF + 06 + cmd + 00 + hi + lo)
static void daTonBefehl(uint8_t cmd, uint16_t arg) {
#if PIN_TON >= 0
  uint8_t b[10] = {0x7E, 0xFF, 0x06, cmd, 0x00, uint8_t(arg >> 8), uint8_t(arg), 0, 0, 0xEF};
  int16_t s = 0; for (int i = 1; i < 7; i++) s -= b[i];
  b[7] = uint8_t(uint16_t(s) >> 8); b[8] = uint8_t(s);
  Serial1.write(b, sizeof(b));
#endif
}

inline void daTonDemarrer() {
#if PIN_TON >= 0
  Serial1.begin(9600, SERIAL_8N1, -1, PIN_TON);                       // nur TX
#endif
}

static uint8_t daTonWaehlen() {
  const uint8_t n = daTon.anzahl;
  switch (daTon.modus) {
    case DA_TON_FEST: return daTon.titel;
    case DA_TON_NAECHSTER: return daTonLetzter % n + 1;
    default: {
      if (n == 1) return 1;
      uint8_t t; do t = random(1, n + 1); while (t == daTonLetzter);   // nicht zweimal derselbe hintereinander
      return t;
    }
  }
}

// Ton anstoßen. test = Testknopf: spielt auch, wenn „Ton bei Bewegung“ aus ist, außerhalb des Zeitplans und in der Pause.
static bool daTonAusloesen(bool test = false) {
  if (!daTonMoeglich()) return false;
  const uint32_t t = millis();
  if (!test) {
    if (!daTon.an || programmeVoulu() == 0) return false;              // Ruhezeit nach Zeitplan
    if (daTonZuletzt && t - daTonZuletzt < daTon.pause * 1000UL) return false;
  }
  daTonNaechsterTitel = daTonWaehlen(); daTonLetzter = daTonNaechsterTitel;
  daTonZuletzt = t ? t : 1;
  daTonSchritt = 1;                                                    // Lautstärke vor jedem Ton (Player evtl. neu gestartet),
  daTonFaellig = max<uint32_t>(t, 2500);                               // nach dem Einschalten braucht der DFPlayer etwa 2 s für die SD-Karte
  Serial.printf("Ton: Titel %u\n", daTonNaechsterTitel);
  return true;
}

inline void daTonBewegung() { daTonAusloesen(false); }                // Anstieg des Bewegungsmelders

inline void daTonBoucle(uint32_t t) {                                  // ohne delay(): der Render-Pfad läuft weiter
  if (!daTonSchritt || int32_t(t - daTonFaellig) < 0) return;
  if (daTonSchritt == 1) { daTonBefehl(0x06, daTon.vol); daTonSchritt = 2; daTonFaellig = t + 100; }   // Player braucht Abstand
  else {
    daTonBefehl(0x12, daTonNaechsterTitel); daTonSchritt = 0;          // /mp3/<nnnn>.mp3
    uint8_t g = daTon.geste;                                           // Geste, wenn die Figur „zu sprechen beginnt“
    if (g == DA_GESTE_ZUFALL) { static const uint8_t w[3] = {DA_GESTE_ZWINKERN, DA_GESTE_ROLLEN, DA_GESTE_NICKEN}; g = w[random(3)]; }
    if (g == DA_GESTE_ZWINKERN) clinDoeil(); else if (g == DA_GESTE_ROLLEN) daAugenRollen(); else if (g == DA_GESTE_NICKEN) daAugenNicken();
  }
}
