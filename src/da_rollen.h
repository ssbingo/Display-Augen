// Display-Augen: Blickgesten. Augenrollen: der Blick wandert zur Seite, im Bogen über oben auf die andere Seite und
// zurück zur Mitte (etwa 1,4 s). Nicken: der Blick geht zweimal nach unten und wieder hoch (etwa 1 s).
// Danach übernimmt wieder die normale Blicksteuerung (majRegard2).
// Auslöser Rollen: App (POST /rollen), Home Assistant (button „Augen rollen“), Geste beim Ton (da_ton.h).
// Auslöser Nicken: App (POST /nicken), Home Assistant (button „Nicken“), Geste beim Ton.
// Läuft im Takt der Hauptschleife und rechnet nur zwei Werte pro Bild (kein Render-Pfad).
// Eingebunden in main.cpp nach da_mimik.h, Hook nach majRegard2().
#pragma once

static uint32_t daRollenStart = 0;                                     // millis() des Starts, 0 = kein Rollen
static float daRollenVonX = 0, daRollenVonY = 0;
static bool daNicken = false;                                          // laufende Geste: true Nicken, false Rollen

static const uint32_t DA_ROLLEN_MS = 1400;
static const float DA_ROLLEN_RX = 20.f, DA_ROLLEN_RY = 16.f;           // Bogen (Grenzen wie majRegard2: ±24 / ±20)
static const uint32_t DA_NICKEN_MS = 1000;
static const float DA_NICKEN_HUB = 12.f;                               // wie weit der Blick nach unten geht

static void daGesteStart(bool nicken) {
  daRollenStart = millis(); if (!daRollenStart) daRollenStart = 1;
  daRollenVonX = E.gx; daRollenVonY = E.gy; daNicken = nicken;
}
inline void daAugenRollen() { daGesteStart(false); }
inline void daAugenNicken() { daGesteStart(true); }

static inline float daGlatt(float u) { return u * u * (3 - 2 * u); }

// Nach majRegard2() aufrufen: überschreibt den Blick, solange das Rollen läuft
inline void daRollenBoucle(uint32_t t) {
  if (!daRollenStart) return;
  const uint32_t d = t - daRollenStart;
  const float rx = DA_ROLLEN_RX * (yeuxDeFace() ? 1.f : -1.f);          // seitliche Augen: Start auf der Nasenseite
  if (d >= (daNicken ? DA_NICKEN_MS : DA_ROLLEN_MS)) {                                             // fertig: normale Blicksteuerung setzt hier fort
    daRollenStart = 0; E.gx = E.gy = 0;
    R2.dx = R2.cx = 0; R2.dy = R2.cy = 0; R2.t0 = t / 1000.f; R2.prochain = t / 1000.f + 0.6f;
    return;
  }
  if (daNicken) {                                                      // zur Mitte, dabei zweimal runter und hoch
    const float u = d / float(DA_NICKEN_MS), k = daGlatt(min(u / 0.15f, 1.f));
    const float w = daGlatt(min(u / 0.1f, 1.f)) * daGlatt(min((1 - u) / 0.15f, 1.f));   // nur Anfang und Ende weich
    E.gx = daRollenVonX * (1 - k);
    E.gy = daRollenVonY * (1 - k) + DA_NICKEN_HUB * w * sinf(2 * PI * 2 * u) * (sinf(2 * PI * 2 * u) > 0 ? 1.f : 0.5f);
    R2.prochain = t / 1000.f + 0.6f;
    return;
  }
  const float u = d / float(DA_ROLLEN_MS);
  if (u < 0.2f) {                                                      // zur Seite
    const float k = daGlatt(u / 0.2f);
    E.gx = daRollenVonX + (-rx - daRollenVonX) * k; E.gy = daRollenVonY * (1 - k);
  } else if (u < 0.8f) {                                               // Bogen über oben (gy negativ = oben)
    const float a = PI + PI * daGlatt((u - 0.2f) / 0.6f);
    E.gx = rx * cosf(a); E.gy = DA_ROLLEN_RY * sinf(a);
  } else {                                                             // zurück zur Mitte
    const float k = daGlatt((u - 0.8f) / 0.2f);
    E.gx = rx * (1 - k); E.gy = 0;
  }
  R2.prochain = t / 1000.f + 0.6f;                                     // keine neue Sakkade mittendrin
}
