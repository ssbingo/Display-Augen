// Display-Augen: Augenbrauen, Mimik und Blinzeln bei Blickwechseln.
// Eingebunden von main.cpp direkt nach da_figure.h. Hooks: majRegard2 (Blinzeln), loop (daMimik), dessiner /
// dessinerKawaii (getrennte Bilder, daBrauenOeil), bandeRealiste / bandeKawaii (daBrauenBande).
//
// Beobachtet an Cartoon-Figuren:
//   - Brauen tragen den Ausdruck: dick, dunkel, sichelförmig, spitz auslaufend, mit Abstand über dem Auge.
//     neutral · froh (hoch, stark gewölbt) · besorgt (innen hoch) · skeptisch (eine Braue höher) ·
//     verträumt (Lider halb zu, Brauen entspannt hoch)
//   - Blick nach oben hebt die Brauen mit, Blinzeln zieht sie kurz herunter.
//   - Große Blickwechsel kommen mit einem Blinzeln.
// Die Braue liegt auf dem Display: mit Brauen sitzt das Oberlid etwas tiefer, darüber ist Platz in Lidfarbe.
#pragma once

#ifndef DA_BRAUE_INNEN_G
#define DA_BRAUE_INNEN_G  (-SENS_G)   // Augen vorne: Richtung (+1 = +x, -1 = -x), in der das innere Brauenende des linken
#endif                                // Auges liegt (zur Gesichtsmitte); am Gerät prüfen, sonst umdrehen
static const uint8_t DA_BRAUE_RGB[3] = {40, 30, 32};

// ------------------------------------------------------------------ Blinzeln bei Blickwechseln
// Wahrscheinlichkeit, dass ein Blicksprung der Weite amp (px) ein Blinzeln auslöst (vorher pauschal 18 %)
static float daProbaClignSaccade(float amp) { return amp > 14 ? 0.75f : amp > 7 ? 0.30f : 0.06f; }

// ------------------------------------------------------------------ Ausdrücke
struct DaExpr { float base, arc, pente, lid; };   // Brauenhöhe (+ = tiefer), Wölbung, Neigung (+ = innen höher), Lid zusätzlich
enum { DA_NEUTRE, DA_FROH, DA_BESORGT, DA_SKEPTISCH, DA_TRAEUMT, DA_NB_EXPR };
static const DaExpr DA_EXPR[DA_NB_EXPR][2] = {    // [Ausdruck][Auge 0 links, 1 rechts]
  {{0, 10, 0, 0},          {0, 10, 0, 0}},
  {{-8, 16, -2, 0},        {-8, 16, -2, 0}},
  {{-10, 4, 14, 0},        {-10, 4, 14, 0}},
  {{-10, 14, 3, 0},        {4, 3, -8, 0.12f}},
  {{-7, 13, 4, 0.34f},     {-7, 13, 4, 0.34f}},
};
static const uint8_t DA_EXPR_POIDS[DA_NB_EXPR] = {50, 20, 12, 10, 8};   // Häufigkeit in %

static struct {
  DaExpr cur[2] = {{0, 10, 0, 0}, {0, 10, 0, 0}};
  uint8_t expr = DA_NEUTRE; uint32_t prochain = 3000;
  float repos = 0;
} DM;

static bool daBrauenAn() { return daFig.brauen; }
static float daAlea(float a, float b) { return a + (b - a) * (esp_random() / 4294967295.f); }

// Lid-Anteil der Ausdrücke je Stil: das realistische Lid sitzt in Ruhe tiefer und bewegt sich pro Einheit
// stärker (284 statt 200 px), ohne Ausgleich wäre "verträumt" dort fast geschlossen statt halb.
static inline float daLidFacteur() { return A.style > 0 ? 1.f : 0.55f; }

// Pro Bild in loop(): Ausdruck wählen und weich überblenden; Rückgabe: Ruhestellung des Oberlids für majPaupieres
float daMimik(uint32_t t, float repos) {
  DM.repos = repos;
  if (!daBrauenAn()) return repos;
  if (t >= DM.prochain) {
    int r = esp_random() % 100, e = 0;
    while (e < DA_NB_EXPR - 1 && r >= DA_EXPR_POIDS[e]) r -= DA_EXPR_POIDS[e++];
    DM.expr = e;
    DM.prochain = t + (uint32_t)(daAlea(e == DA_NEUTRE ? 4 : 2.5f, e == DA_NEUTRE ? 11 : 6) * 1000);
  }
  const uint8_t ex = E.sourire > 0.3f ? DA_FROH : DM.expr;               // Aufwachen / Freude: frohe Brauen
  for (int o = 0; o < 2; o++) {
    const DaExpr& z = DA_EXPR[ex][o]; DaExpr& c = DM.cur[o];
    c.base += (z.base - c.base) * 0.08f; c.arc += (z.arc - c.arc) * 0.08f;
    c.pente += (z.pente - c.pente) * 0.08f; c.lid += (z.lid - c.lid) * 0.06f;
  }
  const float lid0 = A.style > 0 ? 0.14f : 0.26f;                        // Platz für die Braue über dem Auge
  return constrain(max(repos, lid0 + daLidFacteur() * (DM.cur[0].lid + DM.cur[1].lid) / 2), 0.f, 0.95f);
}

// Zusätzliches Oberlid für ein einzelnes Auge (skeptisch: ein Auge enger), nur bei getrennten Bildern
float daHaut(int oeil, float haut) {
  if (!daBrauenAn()) return haut;
  const float d = daLidFacteur() * (DM.cur[oeil].lid - (DM.cur[0].lid + DM.cur[1].lid) / 2);
  return constrain(haut + d * (1 - haut), 0.f, 1.f);
}

// Beide Augen getrennt rechnen? Augen vorne: die Brauen müssen gespiegelt sein, das Auge selbst nicht.
// Augen seitlich: das rechte Display spiegelt selbst; getrennt nur bei ungleichen Brauen (skeptisch).
bool daBrauenSepare() {
  if (!daBrauenAn()) return false;
  if (yeuxDeFace()) return true;
  return fabsf(DM.cur[0].base - DM.cur[1].base) > 1.5f || fabsf(DM.cur[0].pente - DM.cur[1].pente) > 1.5f;
}

// ------------------------------------------------------------------ Braue eines Auges zeichnen
// Mittellinie y(u) = Basis − Wölbung·(1−u²) + Neigung·(u … ), u = −1 inneres Ende … +1 äußeres Ende; Dicke spitz auslaufend.
static int16_t DB_C4[240], DB_H4[240];          // je Spalte: Mitte und halbe Dicke in Viertelpixeln (H4 ≤ 0: keine Braue)
static int DB_X0 = 0, DB_X1 = -1, DB_Y0 = 0, DB_Y1 = -1;
static uint16_t DB_PK = 0;

void daBrauenOeil(int oeil, int sens) {
  DB_X1 = -1;
  if (!daBrauenAn()) return;
  const int innen = yeuxDeFace() ? (oeil == 0 ? DA_BRAUE_INNEN_G : -(DA_BRAUE_INNEN_G)) : -sens;
  const DaExpr& z = DM.cur[oeil];
  const float clin = oeil == 0 ? E.clin : 0;
  const float y0 = (A.style > 0 ? 36.f : 50.f) + z.base + 0.45f * E.gy + 6 * max(E.paupiere, clin) + 6 * DM.repos;
  const int L = 66;
  DB_X0 = 120 - L; DB_X1 = 120 + L; DB_Y0 = 240; DB_Y1 = 0;
  for (int x = DB_X0; x <= DB_X1; x++) {
    const float u = -(x - 120) / float(L) * innen;                     // −1 innen … +1 außen
    const float y = y0 - z.arc * (1 - u * u) + z.pente * u * 0.5f;      // Neigung: innen (u<0) höher bei pente > 0
    const float h = 1.5f + 8.0f * powf(max(0.f, 1 - u * u), 0.5f) * (u < 0 ? 1.f : 0.8f + 0.2f * (1 - u));   // spitz auslaufend
    DB_C4[x] = lroundf(4 * y); DB_H4[x] = lroundf(4 * h);
    DB_Y0 = min(DB_Y0, (int)floorf(y - h - 1)); DB_Y1 = max(DB_Y1, (int)ceilf(y + h + 1));
  }
  DB_Y0 = max(DB_Y0, 0); DB_Y1 = min(DB_Y1, 239);
  DB_PK = pk(DA_BRAUE_RGB[0], DA_BRAUE_RGB[1], DA_BRAUE_RGB[2]);
}

// Nach dem Rechnen einer Bande: Braue darüberlegen (nur die betroffenen Zeilen, antialiasiert)
void daBrauenBande(uint16_t* buf, int oy, int fin) {
  if (DB_X1 < DB_X0) return;
  const int ya = max(oy, DB_Y0), yb = min(fin - 1, DB_Y1);
  for (int y = ya; y <= yb; y++) {
    uint16_t* ligne = buf + (y - oy) * 240; const int yc4 = 4 * y + 2;
    const int xa = max(DB_X0, (int)XA[y]), xb = min(DB_X1, (int)XB[y] - 1);
    for (int x = xa; x <= xb; x++) {
      const int h4 = DB_H4[x]; if (h4 <= 0) continue;
      const int d4 = abs(yc4 - DB_C4[x]) - h4;                          // Abstand zum Rand in Viertelpixeln
      if (d4 >= 2) continue;
      if (d4 <= -2) { ligne[x] = DB_PK; continue; }
      const int a = 128 - d4 * 64; int r, g, b; unp(ligne[x], r, g, b);
      r += (DA_BRAUE_RGB[0] - r) * a >> 8; g += (DA_BRAUE_RGB[1] - g) * a >> 8; b += (DA_BRAUE_RGB[2] - b) * a >> 8;
      ligne[x] = pk(r, g, b);
    }
  }
}
