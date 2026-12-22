// Display-Augen: Bewegungsmelder (PIR) und Akkumessung zur Laufzeit ein- und ausschalten.
// Die Pins legt die Platine fest (PIN_PIR / PIN_VBAT in config.h bzw. da_config.h); ob tatsächlich etwas angeschlossen
// ist, stellt der Nutzer in der App bzw. in Home Assistant ein. Standard: beides aus – ein offener PIR-Eingang würde
// zufällig wecken, eine Akkumessung ohne Spannungsteiler läse Unsinn und schickte die Figur in den Tiefschlaf.
// NVS: da_pir, da_akku. Eingebunden in main.cpp nach da_figure.h.
#pragma once
#include <Preferences.h>

struct DaSensoren { bool pir = false, akku = false; };
static DaSensoren daSens;

inline bool daPirMoeglich() { return PIN_PIR >= 0; }                  // Pin auf dieser Platine vorgesehen
inline bool daAkkuMoeglich() { return PIN_VBAT >= 0; }
inline bool daPirAktiv() { return daPirMoeglich() && daSens.pir; }
inline bool daAkkuAktiv() { return daAkkuMoeglich() && daSens.akku; }

inline void daPirPin() {                                               // Pulldown: ohne Sensor bleibt der Eingang ruhig
  if (daPirAktiv()) pinMode(PIN_PIR, INPUT_PULLDOWN);
}

inline void daSensorenCharger(Preferences& p) {
  daSens.pir = p.getBool("da_pir", false);
  daSens.akku = p.getBool("da_akku", false);
}

inline void daSensorenSauver(Preferences& p) {
  p.putBool("da_pir", daSens.pir);
  p.putBool("da_akku", daSens.akku);
}
