// Display-Augen: eigene Einstellungen gegenüber dem Original (GlowEyes von 3DPrint My Idea).
// Wird am Anfang von config.h eingebunden; dort steht für jeden hier gesetzten Wert ein #ifndef.
#pragma once

// Online-Update: Releases des eigenen Repos statt des Originals, damit ein Update aus der App
// oder aus Home Assistant die angepasste Firmware nicht überschreibt.
#define DEPOT_GITHUB    "ssbingo/Display-Augen"

// Eigene Versionsnummer <Original>-da.<n>. Der Release-Workflow setzt sie aus dem Git-Tag
// (v1.9-da.1 -> "1.9-da.1"); dieser Wert gilt nur für lokale Builds.
// Trägerplatine (hardware/traegerplatine) für den XIAO ESP32-S3: Bewegungsmelder an D9 (GPIO8) – nicht an D7/GPIO44
// wie im Original vorgeschlagen, denn GPIO44 ist kein RTC-Pin und kann den S3 nicht aus dem Tiefschlaf wecken –,
// Akkumessung (Teiler 220k/220k) an D0 (GPIO1), DFPlayer (Ton bei Bewegung) an D7 (GPIO44). Ob etwas angeschlossen ist, wird in der App eingestellt (da_sensoren.h).
#if defined(CARTE_XIAO_S3)
#define PIN_PIR    8
#define PIN_VBAT   1
#define PIN_TON   44   // D7: TX zum DFPlayer Mini (nur senden, 9600 Baud, 1 kΩ in Reihe auf der Platine), da_ton.h
#endif

#ifndef VERSION_RENNE
#define VERSION_RENNE   "1.9-da.12"
#endif
