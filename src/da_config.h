// Display-Augen: eigene Einstellungen gegenüber dem Original (GlowEyes von 3DPrint My Idea).
// Wird am Anfang von config.h eingebunden; dort steht für jeden hier gesetzten Wert ein #ifndef.
#pragma once

// Online-Update: Releases des eigenen Repos statt des Originals, damit ein Update aus der App
// oder aus Home Assistant die angepasste Firmware nicht überschreibt.
#define DEPOT_GITHUB    "ssbingo/Display-Augen"

// Eigene Versionsnummer <Original>-da.<n>. Der Release-Workflow setzt sie aus dem Git-Tag
// (v1.9-da.1 -> "1.9-da.1"); dieser Wert gilt nur für lokale Builds.
#ifndef VERSION_RENNE
#define VERSION_RENNE   "1.9-da.1"
#endif
