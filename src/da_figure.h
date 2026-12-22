// Display-Augen: Figurenprofil statt der festen Kreaturen des Originals (Rentier, Hase).
// Die Augen kommen in alle möglichen Figuren; eingestellt werden nur die Eigenschaften, die das Bild betreffen:
//   face  false = Augen seitlich am Kopf (rechtes Auge gespiegelt, Blick zum Passanten geht Richtung Nase)
//         true  = Augen vorn (beide Augen gleich, Blick zum Passanten geradeaus)
//   paup  Lidfarbe (Farbe des Materials um das Auge); der dunklere Lidrand wird daraus berechnet
//   brauen Augenbrauen und Mimik auf dem Display (da_mimik.h)
// Eingebunden von main.cpp direkt nach den Kreaturen (vor preparerStyle2). Befehle: da_figure_web.h.
#pragma once
#include <Preferences.h>

struct DaFigure { uint8_t paup[3], bord[3]; bool face; bool brauen; };
static DaFigure daFig = {{CREATURES[CREATURE].paup[0], CREATURES[CREATURE].paup[1], CREATURES[CREATURE].paup[2]},
                         {CREATURES[CREATURE].bord[0], CREATURES[CREATURE].bord[1], CREATURES[CREATURE].bord[2]},
                         CREATURES[CREATURE].face, false};

static void daFigureCouleur(uint8_t r, uint8_t g, uint8_t b) {       // Lidrand ≈ 70 % der Lidfarbe (wie beim Rentier: 205 → 142)
  daFig.paup[0] = r; daFig.paup[1] = g; daFig.paup[2] = b;
  for (int i = 0; i < 3; i++) daFig.bord[i] = daFig.paup[i] * 69 / 100;
}

// Beim Start (nach reseauCharger): gespeichertes Profil, sonst aus der bisherigen Kreatur übernehmen
void daFigureCharger(Preferences& p) {
  const Creature& alt = CREATURES[PR.creature % NB_CREATURES];
  daFig.face = p.getBool("da_fig_face", alt.face); daFig.brauen = p.getBool("da_fig_brauen", false);
  uint8_t c[3];
  if (p.getBytes("da_fig_paup", c, 3) == 3) daFigureCouleur(c[0], c[1], c[2]);
  else { memcpy(daFig.paup, alt.paup, 3); memcpy(daFig.bord, alt.bord, 3); }
}

void daFigureSauver(Preferences& p) {
  p.putBool("da_fig_face", daFig.face); p.putBool("da_fig_brauen", daFig.brauen); p.putBytes("da_fig_paup", daFig.paup, 3);
}
