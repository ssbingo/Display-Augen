// Vorschau: rechnet Augenbilder mit dem echten Zeichencode der Firmware auf dem PC (ohne Displays/DMA).
#include <cstdint>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cctype>
#include <string>
#include <random>
#include <algorithm>
using std::min; using std::max;
#define IRAM_ATTR
#define PROGMEM
template<class T, class L, class H> static T constrain(T x, L a, H b) { return x < a ? a : (x > b ? b : x); }
static std::mt19937 rng(42);
static uint32_t esp_random() { return rng(); }
static long random(long a, long b) { return a + rng() % (b - a); }
static long random(long b) { return rng() % b; }
static uint32_t T_MS = 0; static uint32_t millis() { return T_MS; } static uint32_t micros() { return T_MS * 1000; }
static const float PI = 3.14159265f;
template<class T> static T sq(T x) { return x * x; }
struct String : std::string { using std::string::string; String(const std::string& s) : std::string(s) {} };
struct LGFX_Device {}; static LGFX_Device ecranG, ecranD;
static uint16_t FB[240 * 240];
static uint32_t tCalc0 = 0;
#define envoyerImage(sens, ecran, lesDeux, calc) calc(FB, 0, 240)
#define CREATURE 0
#define CARACTERE 1
#define STYLE_YEUX 0
#define LUMINOSITE 190
#define PA_NOM "GlowEyes"
#define NOM_RESEAU "gloweyes"
#define SENS_G 1
#define SENS_D -1
#define PIN_PIR 8          // da_sensoren.h: Pins und GPIO-Aufrufe ohne Wirkung
#define PIN_VBAT 1
#define INPUT_PULLDOWN 0
static void pinMode(int, int) {}
#include "textures_oeil.h"
#include "teil1.inc"
#include "teil2.inc"
#include "teil3.inc"
static void couleurYeux(uint8_t* c) { const int t = getenv("TEINTE") ? atoi(getenv("TEINTE")) : 0; for (int i = 0; i < 3; i++) c[i] = TEINTE_RGB[t][3 + i]; }
#define micros() (T_MS*1000)
#include "kawaii.h"

static void ecrire(const char* nom) {
  FILE* f = fopen(nom, "wb"); fprintf(f, "P6\n240 240\n255\n");
  for (int y = 0; y < 240; y++) for (int x = 0; x < 240; x++) {
    const float dx = x + .5f - 120, dy = y + .5f - 120; uint8_t px[3] = {12, 14, 24};
    if (dx * dx + dy * dy <= 120 * 120) { int r, g, b; unp(FB[y * 240 + x], r, g, b); px[0] = r; px[1] = g; px[2] = b; }
    fwrite(px, 1, 3, f);
  }
  fclose(f);
}

int main(int argc, char** argv) {
  // argv: style(0..2) face(0/1) brauen(0/1) expr(0..4) oeil(0/1) gy paupiere datei
  A.style = atoi(argv[1]); daFig.face = atoi(argv[2]); daFig.brauen = atoi(argv[3]);
  const int ex = atoi(argv[4]), oeil = atoi(argv[5]);
  E.gy = atof(argv[6]); E.gx = 0; const float paup = atof(argv[7]);
  memcpy(daFig.paup, CREATURES[0].paup, 3); memcpy(daFig.bord, CREATURES[0].bord, 3);
  if (argc > 9) { unsigned v = strtoul(argv[9] + 1, nullptr, 16); daFig.paup[0] = v >> 16; daFig.paup[1] = v >> 8; daFig.paup[2] = v;
    for (int i = 0; i < 3; i++) daFig.bord[i] = daFig.paup[i] * 69 / 100; }
  preparerStyle2(); appliquerTeinte(TEINTE_RGB[getenv("TEINTE") ? atoi(getenv("TEINTE")) : 0]);   // TEINTE=8: noir
  DM.cur[0] = DA_EXPR[ex][0]; DM.cur[1] = DA_EXPR[ex][1]; DM.prochain = 1u << 31; DM.expr = ex;
  // Ruhestellung des Lids wie in loop(): daMimik
  const float repos = daMimik(0, 0);
  DM.cur[0] = DA_EXPR[ex][0]; DM.cur[1] = DA_EXPR[ex][1];             // ohne Überblendung
  E.paupiere = max(repos, paup);
  const int sens = oeil == 0 ? SENS_G : sensD();
  const float haut = daBrauenSepare() ? daHaut(oeil, E.paupiere) : E.paupiere;
  daBrauenOeil(oeil, sens);
  if (A.style == 0) dessinerRealiste(1.0f, sens, &ecranG, haut, 0.25f * E.paupiere);
  else { preparerKawaii(sens, haut, 0.25f * E.paupiere, false, false); bandeKawaii(FB, 0, 240); }
  ecrire(argv[8]);
  return 0;
}
