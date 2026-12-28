// GlowEyes : renne aux yeux animés. Deux écrans GC9A01 dans les coupelles d'œil, un ESP32 dans la tête.
// Regard qui se promène (saccades), clignements (parfois doubles), pupille qui respire, nez lumineux,
// pilotage par le point d'accès GlowEyes (web.h), Home Assistant (reseau.h), programmation horaire (programme.h),
// mise à jour en ligne depuis GitHub (maj.h). Écran de test au démarrage (flèche « haut » + lettre G / D, ou L / R en anglais).
#include <Arduino.h>
#include <LovyanGFX.hpp>
#include <driver/gpio.h>
#include <esp_sleep.h>
#include "config.h"
#include "credits.h"   // mention de l'auteur (Required Notice de la licence)
#include "logo.h"
float imagesParSeconde = 0;   // cadence mesurée, donnée aussi dans /etat
static_assert(logoEmpreinte(LOGO_RLE, sizeof(LOGO_RLE)) == LOGO_EMPREINTE_ATTENDUE,
              "Required Notice (LICENSE): keep the 3DPrint My Idea logo as is / garder le logo 3DPrint My Idea tel quel");
#include "textures_oeil.h"   // blanc d'œil, motif d'iris, reflets, teintes (outils/exporter_textures.py)

#if CONFIG_IDF_TARGET_ESP32
#define SPI_HOTE SPI3_HOST   // ESP32 classique : VSPI (broches 18 / 23 en direct)
#else
#define SPI_HOTE SPI2_HOST
#endif

// ------------------------------------------------------------------ écrans (même bus SPI, CS séparés)
class Ecran : public lgfx::LGFX_Device {
  lgfx::Panel_GC9A01 panel_;
  lgfx::Bus_SPI bus_;
 public:
  explicit Ecran(int cs) {
    auto b = bus_.config();
    b.spi_host = SPI_HOTE; b.spi_mode = 0; b.freq_write = SPI_FREQ; b.freq_read = 16000000;
    b.spi_3wire = true; b.use_lock = true; b.dma_channel = SPI_DMA_CH_AUTO;
    b.pin_sclk = PIN_SCLK; b.pin_mosi = PIN_MOSI; b.pin_miso = -1; b.pin_dc = PIN_DC;
    bus_.config(b); panel_.setBus(&bus_);
    auto p = panel_.config();
    p.pin_cs = cs; p.pin_rst = -1; p.pin_busy = -1;          // RST commun, piloté à la main
    p.panel_width = 240; p.panel_height = 240; p.memory_width = 240; p.memory_height = 240;
    p.readable = false; p.invert = true; p.rgb_order = false; p.bus_shared = true;
    panel_.config(p);
    setPanel(&panel_);
  }
};
Ecran ecranG(PIN_CS_G), ecranD(PIN_CS_D);
LGFX_Sprite img(&ecranG);
static int BANDE = 240;      // hauteur du sprite : 240 si la mémoire le permet, sinon l'image est dessinée par bandes (ESP32 classique)

static uint16_t c565(uint8_t r, uint8_t g, uint8_t b) { return lgfx::color565(r, g, b); }
#define C(x) c565(x)

// ------------------------------------------------------------------ état de l'animation
struct {
  float gx = 0, gy = 0, sx = 0, sy = 0, tx = 0, ty = 0;   // regard courant, départ, cible
  uint32_t t0 = 0, prochainRegard = 0; uint16_t duree = 100;
  float paupiere = 0;                                     // 0 ouvert … 1 fermé
  int8_t clign = -1; uint32_t tClign = 0, prochainClign = 1500; bool doubleFait = false;
  float sourire = 0;                                      // paupière basse relevée (0..1)
  float clin = 0; uint32_t tClin = 0; bool clinEnCours = false;   // clin d'œil (œil gauche)
  bool yeuxOn = true, endormi = false;                    // yeux allumés (commande), endormi (personne depuis VEILLE_S)
  uint8_t lum = LUMINOSITE;
  uint32_t dernierPassage = 0;
} E;

// Caractère du regard (appli, Home Assistant) : un seul choix règle la vivacité, l'amplitude et les clignements (en %)
struct Caractere { const char* nom; uint8_t vivacite, amplitude, clignement; };
static const Caractere CARACTERES[] = {{"calme", 55, 75, 60}, {"normal", 100, 100, 100}, {"vif", 170, 125, 150}};
static const int NB_CARACTERES = 3;
static const char* const STYLES[] = {"réaliste", "manga", "chibi"};
static const int NB_STYLES = 3;
uint8_t langue = 0;                                    // langue de l'écran de test : 0 inconnue, 1 fr, 2 en (donnée par l'appli), 3 de (DA)
struct { uint8_t caractere = CARACTERE; uint8_t vivacite = 100, amplitude = 100, clignement = 100; uint8_t style = STYLE_YEUX; } A;
#pragma GCC push_options
#pragma GCC optimize("O3")   // rendu des yeux : -O3 (le reste du firmware est en -O2 pour la place)
void choisirCaractere(int i) {
  A.caractere = constrain(i, 0, NB_CARACTERES - 1);
  A.vivacite = CARACTERES[A.caractere].vivacite; A.amplitude = CARACTERES[A.caractere].amplitude; A.clignement = CARACTERES[A.caractere].clignement;
}

static float lisse(float u) { u = constrain(u, 0.f, 1.f); return u * u * (3 - 2 * u); }

void majPaupieres(uint32_t t, float repos) {
  const uint16_t FERME = 75, TENU = 35, OUVRE = 150;
  if (E.clign < 0 && t >= E.prochainClign) { E.clign = 0; E.tClign = t; }
  if (E.clign < 0) { E.paupiere = repos; return; }
  uint32_t d = t - E.tClign;
  if (d < FERME) E.paupiere = repos + (1 - repos) * powf(lisse(d / float(FERME)), 1.4f);
  else if (d < FERME + TENU) E.paupiere = 1;
  else if (d < FERME + TENU + OUVRE) E.paupiere = 1 - (1 - repos) * lisse((d - FERME - TENU) / float(OUVRE));
  else {
    E.paupiere = repos; E.clign = -1;
    if (!E.doubleFait && random(100) < 15) { E.doubleFait = true; E.prochainClign = t + 90; }
    else { E.doubleFait = false; E.prochainClign = t + random(2500, 7000) * 100 / A.clignement; }
  }
}

// ------------------------------------------------------------------ dessin de l'œil réaliste (même rendu que outils/oeil_realiste.py)
// Blanc de l'œil fixe (le globe), iris texturé qui glisse dessus : au repos il est décalé vers l'avant et le bas,
// d'où le croissant blanc en haut à l'arrière, qui s'élargit quand le renne regarde devant et disparaît quand il regarde
// en arrière. Reflets de cornée attachés à l'iris, paupières beige à bord arrondi, ombre portée sous la paupière haute.

static const int RB = 300;                     // rayon du cercle qui dessine le bord des paupières
static int16_t PROF4[240];                     // creux du bord de paupière à la colonne x, en quarts de pixel
static const int LID_N = 168;                  // table des paupières : dd de -1 à +41 px par quarts de pixel
static uint8_t LID_A[LID_N], LID_R[LID_N], LID_G[LID_N], LID_B[LID_N];
static uint8_t OMBRE[92];                      // ombre sous la paupière haute (x/256), par quarts de pixel
static uint8_t ANNEAU[80];                     // léger creux d'ombre autour de l'iris (x/256), d de R-4 à R+16 par quarts
// Le C3 n'a pas de calcul flottant matériel : les racines carrées par pixel passent par des tables indexées par d2
static const int ANN_IN = 4 * (TX_R - 4) * (TX_R - 4), ANN_OUT = 4 * (TX_R + 16) * (TX_R + 16);
static uint8_t ANN_F[((ANN_OUT - ANN_IN) >> 2) + 1];  // facteur d'ombre de l'anneau, par pas de 4 en d2
static uint8_t PUP_A[1024];                     // opacité du bord de la pupille, recalculée à chaque image
// couleur radiale de l'iris, indexée par d2 >> 4 (d2 = (2 x distance)²) : teinte, part du limbe sombre, alpha du bord
struct Radial { uint8_t r, g, b, limbe, alpha; };
static const int RAD_N = (4 * (TX_R + 1) * (TX_R + 1) >> 4) + 1;
static Radial RAD[RAD_N];
static int RAD_OPAQUE = 0;                     // d2 sous lequel l'iris est opaque (alpha 255) : le blanc dessous est inutile
static uint16_t LID_PK[LID_N], LID_AA[LID_N];   // couleur de paupière déjà au format écran, opacité du bord (0..256)
static uint8_t XA[240], XB[240];               // colonnes visibles de chaque ligne (écran rond) : [XA, XB)
static int CO_U0 = 0, CO_U1 = -1, CO_V0 = 0, CO_V1 = -1;   // boîte des reflets de cornée non nuls (indices u, v)

static inline void unp(uint16_t c, int& r, int& g, int& b) {   // c en octets inversés
  c = (c >> 8) | (c << 8);
  r = (c >> 8) & 0xF8; r |= r >> 5; g = (c >> 3) & 0xFC; g |= g >> 6; b = (c << 3) & 0xF8; b |= b >> 5;
}
static inline uint16_t pk(int r, int g, int b) {
  uint16_t c = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3); return (c >> 8) | (c << 8);
}

// Teinte de l'iris : bord sombre, milieu, collerette claire (même calcul que outils/oeil_realiste.py).
// La forme (fondu, collerette) ne dépend pas de la couleur : tables en flash (forme_iris.h, pas de RAM prise),
// la couleur se recalcule en entiers, assez vite pour l'arc-en-ciel qui change de teinte à chaque image.
#include "forme_iris.h"
static_assert(FORME_IRIS_N == RAD_N, "forme_iris.h périmé : relancer outils/exporter_forme_iris.py");
void appliquerTeinte(const uint8_t* t9) {
  static bool forme = false;
  if (!forme) {                                                         // limbe et bord : une fois au démarrage
    forme = true;
    for (int q = 0; q < RAD_N; q++) {
      float rn = 2 * sqrtf(q + 0.5f) / TX_R;
      RAD[q].limbe = lroundf(255 * lisse((rn - 0.80f) / 0.14f)); RAD[q].alpha = lroundf(255 * (1 - lisse((rn - 0.975f) / 0.035f)));
    }
    int q = 0;
    while (q < RAD_N && RAD[q].alpha == 255) q++;
    RAD_OPAQUE = min(q << 4, 4 * (TX_R + 1) * (TX_R + 1));
  }
  for (int q = 0; q < RAD_N; q++) {
    const int tt = RAD_TT[q], co = RAD_CO[q]; int c[3];
    for (int i = 0; i < 3; i++) c[i] = constrain((t9[3 + i] * (255 - tt) + t9[i] * tt + (t9[6 + i] - t9[3 + i]) * co + 127) / 255, 0, 255);
    RAD[q].r = c[0]; RAD[q].g = c[1]; RAD[q].b = c[2];
  }
}
void teinteRGB(uint8_t r, uint8_t g, uint8_t b) {                     // teinte quelconque (sélecteur de couleur)
  float m = max(1, max((int)r, max((int)g, (int)b))), c[3] = {r * 150 / m, g * 150 / m, b * 150 / m};
  const float plus[3] = {6, 6, 8};
  uint8_t t9[9];
  for (int i = 0; i < 3; i++) {
    t9[i] = constrain(lroundf(c[i] * 0.16f + plus[i]), 0, 255); t9[3 + i] = lroundf(c[i]); t9[6 + i] = constrain(lroundf(c[i] * 1.45f + 14), 0, 255);
  }
  appliquerTeinte(t9);
}

// Profil : la même appli et le même firmware servent à plusieurs créatures (choisies dans l'appli, Réglages)
// face : yeux devant (lapin) -> les deux yeux regardent du même côté, même image sur les deux écrans ;
// sinon yeux sur les côtés (renne) -> l'œil droit est en miroir, les deux pupilles partent ensemble vers le nez.
struct Creature { const char* nom; uint8_t paup[3], bord[3]; bool face; };   // paupières : couleur de la pièce autour de l'œil
static const Creature CREATURES[] = {{"renne", {TX_PAUP}, {TX_PAUP_BORD}, false}, {"lapin", {238, 232, 226}, {176, 160, 150}, true}};
static const int NB_CREATURES = 2;
struct { uint8_t creature = CREATURE; String nom = PA_NOM; } PR;
const char* nomAppareil() { return PR.nom.c_str(); }
#include "da_figure.h"   // DA: Figurenprofil (Augenstellung, Lidfarbe) statt fester Kreaturen
bool yeuxDeFace() { return daFig.face; }                               // DA: aus dem Figurenprofil
static int sensD() { return yeuxDeFace() ? SENS_G : SENS_D; }          // sens de l'œil droit selon la créature
#include "da_mimik.h"    // DA: Augenbrauen, Mimik, Blinzeln bei Blickwechseln
#include "da_sensoren.h" // DA: Bewegungsmelder und Akkumessung in der App schaltbar
String nomReseau() {                                                   // « Mon Renne » -> monrenne (http://monrenne.local)
  String s; for (char c : PR.nom) { if (isalnum(c)) s += (char)tolower(c); }
  return s.length() ? s : String(NOM_RESEAU);
}

void preparerStyle2() {
  for (int x = 0; x < 240; x++) { float dx = x + 0.5f - 120; PROF4[x] = lroundf(4 * (RB - sqrtf(RB * RB - dx * dx))); }
  const DaFigure& cr = daFig;                                          // DA: Lidfarbe aus dem Figurenprofil
  const float P[3] = {(float)cr.paup[0], (float)cr.paup[1], (float)cr.paup[2]}, PB[3] = {(float)cr.bord[0], (float)cr.bord[1], (float)cr.bord[2]};
  for (int q = 0; q < LID_N; q++) {
    float dd = (q - 4) / 4.f;
    LID_A[q] = lroundf(255 * lisse((dd + 0.8f) / 1.6f));
    float k = lisse(dd / 7.f), f = 1 - 0.10f * lisse((dd - 7) / 30.f);
    LID_R[q] = lroundf((PB[0] + (P[0] - PB[0]) * k) * f); LID_G[q] = lroundf((PB[1] + (P[1] - PB[1]) * k) * f);
    LID_B[q] = lroundf((PB[2] + (P[2] - PB[2]) * k) * f);
  }
  for (int q = 0; q < 92; q++) OMBRE[q] = lroundf(255 * (0.55f + 0.45f * lisse(q / 4.f / 22.f)));
  for (int q = 0; q < 80; q++) { float u = (q / 4.f - 4 - 2) / 4.f; ANNEAU[q] = lroundf(255 * (1 - 0.22f * expf(-u * u))); }
  for (int k = 0; k < (int)sizeof(ANN_F); k++) {
    int q = constrain((int)lroundf((sqrtf((float)(ANN_IN + 4 * k + 2)) * 0.5f - (TX_R - 4)) * 4), 0, 79);
    ANN_F[k] = ANNEAU[q];
  }
  for (int q = 0; q < LID_N; q++) { LID_PK[q] = pk(LID_R[q], LID_G[q], LID_B[q]); LID_AA[q] = LID_A[q] + (LID_A[q] >> 7); }
  for (int y = 0; y < 240; y++) {                // écran rond : on ne calcule pas les coins (rayon 121, un peu de marge)
    const float dy = y + 0.5f - 120, w = 121.f * 121.f - dy * dy;
    const int dx = w > 0 ? (int)ceilf(sqrtf(w)) : 0;
    XA[y] = max(0, 120 - dx); XB[y] = min(240, 120 + dx);
  }
  const int D = 2 * TX_R;                        // reflets de cornée : boîte des valeurs non nulles
  CO_U0 = D; CO_U1 = -1; CO_V0 = D; CO_V1 = -1;
  for (int v = 0; v < D; v++)
    for (int u = 0; u < D; u++)
      if (CORNEE_M[v * D + u]) { CO_U0 = min(CO_U0, u); CO_U1 = max(CO_U1, u); CO_V0 = min(CO_V0, v); CO_V1 = max(CO_V1, v); }
}

// Comportement : saccades à vitesse « main sequence » avec petit dépassement, micro-saccades, pupille qui change et ondule.
struct { float dx = 0, dy = 0, cx = 0, cy = 0, t0 = 0, duree = 1, prochain = 0.6f, micro = 0.3f, pup = 46, pupC = 46; } R2;
static float hasard(float a, float b) { return a + (b - a) * (esp_random() / 4294967295.f); }

void majRegard2(float t) {
  if (t >= R2.prochain) {
    const float k = A.amplitude / 100.f;
    float cx, cy;
    if (hasard(0, 1) < 0.35f) {                                                       // vers le passant
      if (yeuxDeFace()) { cx = hasard(-4, 4); cy = hasard(-4, 3); }                   // yeux devant : droit devant
      else { cx = hasard(6, 16); cy = hasard(-8, 2); }                                // yeux sur les côtés : vers le nez
    }
    else { float a = hasard(0, 6.283f), m = hasard(4, 17); cx = m * cosf(a); cy = 0.8f * m * sinf(a); }
    cx = constrain(cx * k, -24.f, 24.f); cy = constrain(cy * k, -20.f, 20.f);
    float amp = hypotf(cx - E.gx, cy - E.gy);
    R2.dx = E.gx; R2.dy = E.gy; R2.cx = cx; R2.cy = cy; R2.t0 = t; R2.duree = 0.02f + 0.0066f * amp;
    R2.prochain = t + R2.duree + hasard(0.35f, 2.6f) * 100 / A.vivacite; R2.micro = t + R2.duree + hasard(0.15f, 0.5f);
    if (hasard(0, 1) < daProbaClignSaccade(amp) && E.clign < 0) E.prochainClign = millis();   // DA: je weiter der Blicksprung, desto eher
    if (hasard(0, 1) < 0.3f) R2.pupC = hasard(40, 54);
  }
  float u = constrain((t - R2.t0) / R2.duree, 0.f, 1.f);
  float k = 1 - (1 - u) * (1 - u) * (1 - u) + 0.08f * sinf(PI * u) * u;
  E.gx = R2.dx + (R2.cx - R2.dx) * k; E.gy = R2.dy + (R2.cy - R2.dy) * k;
  if (t >= R2.micro && u >= 1) {
    R2.cx += hasard(-1.5f, 1.5f); R2.cy += hasard(-1.2f, 1.2f); R2.dx = R2.cx; R2.dy = R2.cy; R2.micro = t + hasard(0.3f, 1.0f);
  }
  R2.pup += (R2.pupC - R2.pup) * 0.04f;
}

static uint32_t usCalc = 0, usEnvoi = 0;                               // mesure : calcul de l'image / attente de l'envoi SPI
// Envoi par DMA : le sprite est coupé en deux tampons de BANDE/2 lignes ; pendant qu'un tampon part vers les écrans,
// le processeur calcule l'autre. Données déjà au format de l'écran (octets inversés).
static uint16_t* tampon(int i) { return (uint16_t*)img.getBuffer() + i * 240 * (BANDE / 2); }
static void envoyerDMA(LGFX_Device* e, int oy, int h, uint16_t* p) { e->startWrite(); e->pushImageDMA(0, oy, 240, h, (const lgfx::swap565_t*)p); }
static void finDMA(LGFX_Device* e) { if (e) { e->waitDMA(); e->endWrite(); } }

// Envoi commun (ENVOI_COMMUN) : les deux écrans reçoivent la même bande en un seul envoi, CS de l'œil droit tenu bas
// pendant que la bibliothèque pilote celui de l'œil gauche. Le miroir de l'œil droit est fait par l'écran lui-même
// (rotation « retournée » de LovyanGFX : MADCTL), donc plus de copie en miroir ni de second envoi.
// Les deux écrans n'ont pas de décalage d'adresse (240 x 240 pleins) : la même fenêtre vaut pour les deux.
static bool communEnCours = false;
static void envoyerCommun(int oy, int h, uint16_t* p) {
  ecranG.startWrite(); lgfx::gpio_lo(PIN_CS_D); communEnCours = true;
  ecranG.pushImageDMA(0, oy, 240, h, (const lgfx::swap565_t*)p);
}
static void finCommun() { if (communEnCours) { ecranG.waitDMA(); ecranG.endWrite(); lgfx::gpio_hi(PIN_CS_D); communEnCours = false; } }

static bool modeCommun = false;
static void communDebut() {
  if (modeCommun) return;
  modeCommun = true;
  ecranG.setRotation(ROTATION_G);                                      // oublie la fenêtre mémorisée : tout sera renvoyé
  ecranD.setRotation(sensD() != SENS_G ? (((ROTATION_D + 2) & 3) | 4) : ROTATION_D);   // miroir horizontal matériel
}
static void communFin() {                                              // avant tout dessin séparé d'un écran
  finCommun();
  if (!modeCommun) return;
  modeCommun = false;
  ecranD.setRotation(ROTATION_D);                                      // rotation normale, fenêtre mémorisée oubliée
  ecranG.setRotation(ROTATION_G);
}
// Paramètres d'une image (calculés une fois, lus par le calcul des bandes)
struct Cadre { int ix, iy, sens, p_in, p_out, n_pup, yh4, yb4, cu0, cu1; };

// Calcul d'une bande de lignes [oy, fin) dans buf. En RAM d'instructions (pas de défaut de cache sur le code), coins
// de l'écran rond sautés, blanc de l'œil lu seulement hors de l'iris opaque, reflets de cornée testés dans leur boîte.
static void IRAM_ATTR calculerBande(uint16_t* buf, int oy, int fin, const Cadre& c) {
  const int R = TX_R, D = 2 * R;
  const int ix = c.ix, iy = c.iy, p_in = c.p_in, p_out = c.p_out, n_pup = c.n_pup, yh4 = c.yh4, yb4 = c.yb4;
  const int a_in = ANN_IN, a_out = ANN_OUT, opq = RAD_OPAQUE, lim_iris = 4 * (R + 1) * (R + 1);
  const unsigned cuw = (unsigned)(c.cu1 - c.cu0);
  for (int y = oy; y < fin; y++) {
    const int yc4 = 4 * y + 2, v = y - (iy - R), dy2 = 2 * (y - iy) + 1, dy2s = dy2 * dy2;
    const bool vIn = (unsigned)v < (unsigned)D, vCo = v >= CO_V0 && v <= CO_V1;
    uint16_t* ligne = buf + (y - oy) * 240; const uint16_t* scl = SCLERE_TEX + y * 240;
    const uint8_t* irow = IRIS_F + (vIn ? v * D : 0); const uint8_t* crow = CORNEE_M + (vIn ? v * D : 0);
    for (int x = XA[y], xb = XB[y]; x < xb; x++) {
      const int p4 = PROF4[x], eh4 = yh4 - p4, eb4 = yb4 + p4;
      const int qh = eh4 - yc4 + 4, qb = yc4 - eb4 + 4;                  // indices des paupières (dd + 1 px, en quarts)
      if (qh >= 8 || qb >= 8) { ligne[x] = LID_PK[min(max(qh, qb), LID_N - 1)]; continue; }   // dans une paupière
      const int dx2 = 2 * (x - ix) + 1, d2 = dx2 * dx2 + dy2s;          // distance au centre de l'iris (x2)²
      const int u = x - (ix - R);
      int r, g, b;
      if (d2 < opq) {                                                   // iris opaque (dans la boîte de l'iris)
        if (d2 <= p_in) { r = 3; g = 4; b = 8; }                        // cœur de la pupille
        else {
          const Radial& rc = RAD[d2 >> 4]; const int f = irow[u];
          r = min(255, rc.r * f >> 7); g = min(255, rc.g * f >> 7); b = min(255, rc.b * f >> 7);
          const int l = rc.limbe + (rc.limbe >> 7);
          r += (7 - r) * l >> 8; g += (9 - g) * l >> 8; b += (16 - b) * l >> 8;
          if (d2 < p_out) {                                             // bord adouci de la pupille
            const int pa = PUP_A[min(n_pup - 1, (d2 - p_in) >> 2)] + 1;
            r += (3 - r) * pa >> 8; g += (4 - g) * pa >> 8; b += (8 - b) * pa >> 8;
          }
        }
        if (vCo && (unsigned)(u - c.cu0) <= cuw) {                     // reflets de cornée (miroir pour l'autre œil)
          const int m0 = crow[c.sens > 0 ? u : D - 1 - u], m = m0 + (m0 >> 7);
          if (m) { r += (255 - r) * m >> 8; g += (255 - g) * m >> 8; b += (255 - b) * m >> 8; }
        }
      } else {
        unp(scl[x], r, g, b);
        if (d2 > a_in && d2 < a_out) {                                  // creux d'ombre autour de l'iris
          const int f = ANN_F[(d2 - a_in) >> 2];
          r = r * f >> 8; g = g * f >> 8; b = b * f >> 8;
        }
        if (vIn && (unsigned)u < (unsigned)D) {
          if (d2 <= p_in) { r = 3; g = 4; b = 8; }
          else if (d2 < lim_iris) {                                     // bord de l'iris : teinte radiale x motif, fondu
            const Radial& rc = RAD[d2 >> 4]; const int f = irow[u];
            int ri = min(255, rc.r * f >> 7), gi = min(255, rc.g * f >> 7), bi = min(255, rc.b * f >> 7);
            const int l = rc.limbe + (rc.limbe >> 7), a = rc.alpha + (rc.alpha >> 7);
            ri += (7 - ri) * l >> 8; gi += (9 - gi) * l >> 8; bi += (16 - bi) * l >> 8;
            r += (ri - r) * a >> 8; g += (gi - g) * a >> 8; b += (bi - b) * a >> 8;
          }
          if (d2 > p_in && d2 < p_out) {
            const int pa = PUP_A[min(n_pup - 1, (d2 - p_in) >> 2)] + 1;
            r += (3 - r) * pa >> 8; g += (4 - g) * pa >> 8; b += (8 - b) * pa >> 8;
          }
          if (vCo && (unsigned)(u - c.cu0) <= cuw) {
            const int m0 = crow[c.sens > 0 ? u : D - 1 - u], m = m0 + (m0 >> 7);
            if (m) { r += (255 - r) * m >> 8; g += (255 - g) * m >> 8; b += (255 - b) * m >> 8; }
          }
        }
      }
      const int s = yc4 - eh4;                                           // ombre sous la paupière haute
      if (s > 0 && s < 92) { const int o = OMBRE[s]; r = r * o >> 8; g = g * o >> 8; b = b * o >> 8; }
      const int q = max(qh, qb);                                         // bord des paupières (antialiasé)
      if (q > 0) { const int a = LID_AA[q]; r += (LID_R[q] - r) * a >> 8; g += (LID_G[q] - g) * a >> 8; b += (LID_B[q] - b) * a >> 8; }
      ligne[x] = pk(r, g, b);
    }
  }
}

// Envoi d'une image calculée par bandes (calc remplit les lignes [oy, fin) du tampon), sur un écran ou les deux.
// lesDeux : l'image part aussi vers l'œil droit (en miroir pour le renne), pour ne la calculer qu'une fois.
static uint32_t tCalc0 = 0;
static void envoyerImage(int sens, LGFX_Device* ecran, bool lesDeux, void (*calc)(uint16_t*, int, int)) {
  const int H = BANDE / 2;
  uint32_t t0 = tCalc0;
#if ENVOI_COMMUN
  if (lesDeux) communDebut(); else communFin();
#else
  communFin();
#endif
  LGFX_Device* enCours = nullptr; int iT = 0;                          // écran dont l'envoi DMA est en cours, tampon de calcul
  for (int oy = 0; oy < 240; oy += H) {
    const int fin = min(240, oy + H);
    uint16_t* buf = tampon(iT);
    calc(buf, oy, fin);
    uint32_t t1 = micros(); usCalc += t1 - t0;
    const int h = fin - oy;
    if (modeCommun) {                                                  // un seul envoi vers les deux écrans
      finCommun(); envoyerCommun(oy, h, buf); iT ^= 1;
    } else if (lesDeux) {                                              // sans envoi commun : copie (en miroir) puis 2 envois
      finDMA(enCours);
      envoyerDMA(ecran, oy, h, buf); enCours = ecran;
      uint16_t* b2 = tampon(1);
      if (sensD() != sens) for (int y = 0; y < h; y++) { const uint16_t* l = buf + y * 240; uint16_t* m = b2 + y * 240; for (int x = 0; x < 240; x++) m[x] = l[239 - x]; }
      else memcpy(b2, buf, h * 240 * 2);
      finDMA(ecran); envoyerDMA(&ecranD, oy, h, b2); enCours = &ecranD;
    } else {
      finDMA(enCours); envoyerDMA(ecran, oy, h, buf); enCours = ecran; iT ^= 1;
    }
    t0 = micros(); usEnvoi += t0 - t1;
  }
  finDMA(enCours);                    // l'envoi commun de la dernière bande continue pendant la suite de la boucle :
}                                     // finCommun() l'attend avant tout autre usage du bus (image suivante, veille)

static Cadre cadreR;
static void bandeRealiste(uint16_t* buf, int oy, int fin) { calculerBande(buf, oy, fin, cadreR); daBrauenBande(buf, oy, fin); }   // DA: Brauen

void dessinerRealiste(float t, int sens, LGFX_Device* ecran, float haut, float bas, bool lesDeux = false) {
  tCalc0 = micros();
  const int R = TX_R, D = 2 * R;
  Cadre& c = cadreR;
  c.sens = sens;
  c.ix = 120 - sens * lroundf(E.gx + TX_OFF_X); c.iy = 120 + lroundf(E.gy + TX_OFF_Y);
  const float pup = R2.pup + 1.2f * sinf(t * 2.9f) + 0.6f * sinf(t * 7.3f);
  c.p_in = (int)floorf(4 * (pup - 1) * (pup - 1)); c.p_out = (int)ceilf(4 * (pup + 1) * (pup + 1));
  c.n_pup = min((int)sizeof(PUP_A), ((c.p_out - c.p_in) >> 2) + 1);
  for (int k = 0; k < c.n_pup; k++) PUP_A[k] = min(255L, lroundf(256 * (1 - lisse((sqrtf((float)(c.p_in + 4 * k + 2)) * 0.5f - pup + 1) / 2))));
  c.yh4 = lroundf(4 * (8 + haut * 284 + 0.35f * E.gy)); c.yb4 = lroundf(4 * (258 - bas * 80 + 0.15f * E.gy));
  if (sens > 0) { c.cu0 = CO_U0; c.cu1 = CO_U1; } else { c.cu0 = D - 1 - CO_U1; c.cu1 = D - 1 - CO_U0; }
  envoyerImage(sens, ecran, lesDeux, bandeRealiste);
}

#include "kawaii.h"        // styles « manga » et « chibi »
#pragma GCC pop_options

void dessiner(uint32_t t) {
  if (A.style > 0) { dessinerKawaii(t / 1000.f); return; }
  const float bas = 0.25f * E.paupiere + 0.5f * E.sourire;            // clin d'œil : œil gauche seulement, la joue remonte
  if (E.clin > 0 || daBrauenSepare()) {                               // DA: getrennt auch für Brauen (da_mimik.h)
    daBrauenOeil(0, SENS_G);
    dessinerRealiste(t / 1000.f, SENS_G, &ecranG, daHaut(0, max(E.paupiere, E.clin)), bas + 0.3f * E.clin);
    daBrauenOeil(1, sensD());
    dessinerRealiste(t / 1000.f, sensD(), &ecranD, daHaut(1, E.paupiere), bas);
  } else { daBrauenOeil(0, SENS_G); dessinerRealiste(t / 1000.f, SENS_G, &ecranG, E.paupiere, bas, true); }   // même image, en miroir
}

void luminosite(uint8_t v) { ledcWrite(PIN_BL, v); }

int vbat_mV() {
#if PIN_VBAT >= 0
  if (!daAkkuAktiv()) return 0;                                        // DA: Akkumessung in der App abgeschaltet
  uint32_t s = 0; for (int i = 0; i < 8; i++) s += analogReadMilliVolts(PIN_VBAT);
  return int(s / 8) * 2;                                               // pont diviseur par 2
#else
  return 0;                                                            // pas de mesure
#endif
}

// ------------------------------------------------------------------ couleur des yeux, clignements
const int TEINTE_PERSO = -1, TEINTE_ARC = -2;                         // couleur libre, arc-en-ciel
int teinteIdx = TEINTE_YEUX;
uint8_t teintePerso[3] = {120, 60, 160}, teinteArc[3] = {255, 0, 0};

void couleurYeux(uint8_t* c) {
  if (teinteIdx >= 0) for (int i = 0; i < 3; i++) c[i] = TEINTE_RGB[teinteIdx][3 + i];
  else memcpy(c, teinteIdx == TEINTE_ARC ? teinteArc : teintePerso, 3);
}
void choisirTeinte(int i) { teinteIdx = constrain(i, 0, NB_TEINTES - 1); appliquerTeinte(TEINTE_RGB[teinteIdx]); }
void choisirRGB(uint8_t r, uint8_t g, uint8_t b) {
  teinteIdx = TEINTE_PERSO; teintePerso[0] = r; teintePerso[1] = g; teintePerso[2] = b; teinteRGB(r, g, b);
}
void majArcEnCiel(uint32_t t) {                                        // arc-en-ciel : un tour de couleurs en ARC_YEUX_MS
  if (teinteIdx != TEINTE_ARC) return;
  const uint32_t h = (t % ARC_YEUX_MS) * 1536 / ARC_YEUX_MS, f = h & 255;   // 6 secteurs de 256
  uint8_t c[3];
  switch (h >> 8) {
    case 0: c[0] = 255; c[1] = f; c[2] = 0; break;       case 1: c[0] = 255 - f; c[1] = 255; c[2] = 0; break;
    case 2: c[0] = 0; c[1] = 255; c[2] = f; break;       case 3: c[0] = 0; c[1] = 255 - f; c[2] = 255; break;
    case 4: c[0] = f; c[1] = 0; c[2] = 255; break;       default: c[0] = 255; c[1] = 0; c[2] = 255 - f;
  }
  memcpy(teinteArc, c, 3); teinteRGB(c[0], c[1], c[2]);
}
void choisirArcEnCiel() { teinteIdx = TEINTE_ARC; majArcEnCiel(millis()); }
void cligner() { if (E.clign < 0) E.prochainClign = millis(); }
void clinDoeil() { if (!E.clinEnCours) { E.clinEnCours = true; E.tClin = millis(); } }

// ------------------------------------------------------------------ ouverture / fermeture des yeux
void fermerYeux() {                                                    // paupières qui se ferment, puis écrans éteints
  for (int k = 0; k <= 30; k++) { E.paupiere = k / 30.f; dessiner(millis()); delay(15); }
  for (int k = E.lum; k >= 0; k -= 8) { luminosite(k); delay(10); }
  luminosite(0); communFin(); ecranG.sleep(); ecranD.sleep();
}
void ouvrirYeux() {
  ecranG.wakeup(); ecranD.wakeup();
  E.paupiere = 1; E.clign = 0; E.tClign = millis() - 110;              // les paupières s'ouvrent (fin d'un clignement)
  dessiner(millis()); luminosite(E.lum); E.sourire = 1;
}
bool yeuxVisibles() { return E.yeuxOn && !E.endormi; }
void allumerYeux(bool on) {
  if (on == E.yeuxOn) return;
  bool avant = yeuxVisibles(); E.yeuxOn = on;
  if (avant && !yeuxVisibles()) fermerYeux();
  if (!avant && yeuxVisibles()) ouvrirYeux();
}

#include "nez.h"

// ------------------------------------------------------------------ réglages gardés en mémoire (NVS)
#include <Preferences.h>
static Preferences prefs;

void sauver() {
  prefs.putChar("teinte", teinteIdx); prefs.putBytes("perso", teintePerso, 3); prefs.putUChar("lum", E.lum);
  prefs.putBool("yeux", E.yeuxOn);
  prefs.putBool("nez", N.on); prefs.putUChar("nez_e", N.effet); prefs.putUChar("nez_l", N.lum);
  uint8_t c[3] = {N.r, N.g, N.b}; prefs.putBytes("nez_c", c, 3);
  prefs.putUChar("carac", A.caractere); prefs.putUChar("style", A.style);
}

#include "progression.h"   // progression des mises à jour sur les yeux
#include "commandes.h"     // commandes communes appli / Home Assistant
#include "programme.h"     // plages horaires
#include "reseau.h"        // WiFi maison, MQTT, NTP
#include "maj.h"           // mise à jour en ligne (GitHub)
#include "da_figure_web.h" // DA: Befehle für das Figurenprofil (App, Home Assistant)
#include "da_sensoren_web.h" // DA: Bewegungsmelder/Akkumessung schalten (App, Home Assistant)
#include "da_rollen.h"       // DA: Augenrollen (App-Knopf, Home Assistant, Geste beim Ton)
#include "da_ton.h"          // DA: Ton bei Bewegung (DFPlayer Mini an PIN_TON)
#include "da_ton_web.h"      // DA: Ton einstellen (App, Home Assistant)
#include "da_iobroker.h"     // DA: Einzelwert-Themen für ioBroker (MQTT)
#include "da_wlan.h"       // DA: Einrichtung über Hotspot, Hotspot nur als Notfall, Zugangsdaten auf den Augen
#include "web.h"           // point d'accès GlowEyes + appli web

void charger() {
  prefs.begin("renne", false);
  reseauCharger(); programmeCharger();
  daFigureCharger(prefs);                                              // DA: Figurenprofil (braucht PR.creature für die Übernahme)
  daSensorenCharger(prefs);                                            // DA: Bewegungsmelder, Akkumessung
  daTonCharger(prefs);                                                 // DA: Ton bei Bewegung
  daIoCharger(prefs);                                                  // DA: ioBroker-Themen
  langue = prefs.getUChar("langue", 0) % 4;                         // DA: 3 = de
  choisirCaractere(prefs.getUChar("carac", CARACTERE)); A.style = prefs.getUChar("style", STYLE_YEUX) % NB_STYLES;
  if (!prefs.isKey("teinte")) return;                                  // premier démarrage : valeurs de config.h
  teinteIdx = prefs.getChar("teinte", TEINTE_YEUX); prefs.getBytes("perso", teintePerso, 3);
  E.lum = prefs.getUChar("lum", LUMINOSITE); E.yeuxOn = prefs.getBool("yeux", true);
  N.on = prefs.getBool("nez", NEZ_ALLUME); N.effet = prefs.getUChar("nez_e", NEZ_EFFET) % NB_NEZ_EFFETS;
  N.lum = prefs.getUChar("nez_l", NEZ_LUMINOSITE);
  uint8_t c[3]; if (prefs.getBytes("nez_c", c, 3) == 3) { N.r = c[0]; N.g = c[1]; N.b = c[2]; }
}

// ------------------------------------------------------------------ veille profonde
void dormir(bool reveilPIR, uint32_t secondes = 0) {                   // seul (sans réseau ni point d'accès), batterie basse,
  if (yeuxVisibles()) fermerYeux();                                    // ou hors des plages horaires
  finCommun();
  majNez(millis(), false);
  ledcDetach(PIN_BL); pinMode(PIN_BL, OUTPUT); digitalWrite(PIN_BL, LOW);
  gpio_hold_en((gpio_num_t)PIN_BL);
#if CONFIG_IDF_TARGET_ESP32 || CONFIG_IDF_TARGET_ESP32S3
  gpio_deep_sleep_hold_en();
#endif
#if PIN_PIR >= 0 && SOC_PM_SUPPORT_EXT0_WAKEUP
  if (reveilPIR) esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_PIR, 1);
#elif PIN_PIR >= 0
  if (reveilPIR) esp_deep_sleep_enable_gpio_wakeup(1ULL << PIN_PIR, ESP_GPIO_WAKEUP_GPIO_HIGH);
#endif
  if (secondes) esp_sleep_enable_timer_wakeup(uint64_t(secondes) * 1000000ULL);
  Serial.printf("dodo (%u s)\n", secondes); Serial.flush();
  esp_deep_sleep_start();
}

// ------------------------------------------------------------------ écran de test (orientation et câblage)
static void dessinerLogo(int oy) {                       // logo 3DPrint My Idea centré, décodé depuis les plages de logo.h
  const int x0 = (240 - LOGO_L) / 2, y0 = (240 - LOGO_H) / 2;
  int x = 0, y = 0;
  for (size_t i = 0; i < sizeof(LOGO_RLE); i++) {
    const uint8_t b = LOGO_RLE[i], n = b < 128 ? b + 1 : ((b >> 5) & 3) + 1;
    if (b >= 128) img.drawFastHLine(x0 + x, y0 + y - oy, n, LOGO_PAL[b & 31]);
    if ((x += n) >= LOGO_L) { x = 0; y++; }
  }
}

void ecranTest() {
  for (int k = 0; k < 2; k++)                            // d'abord le logo, entier sur chaque œil
    for (int oy = 0; oy < 240; oy += BANDE) {
      img.fillScreen(TFT_BLACK); dessinerLogo(oy);
      img.pushSprite(k == 0 ? (LGFX_Device*)&ecranG : (LGFX_Device*)&ecranD, 0, oy);
    }
  delay(LOGO_S * 1000);
  static const char* const LETTRES[4][2] = {{"G/L", "D/R"}, {"G", "D"}, {"L", "R"}, {"L", "R"}};   // langue inconnue : les deux ; DA: de = L / R
  for (int k = 0; k < 2; k++) {
    for (int oy = 0; oy < 240; oy += BANDE) {
      img.fillScreen(TFT_BLACK);
      img.fillTriangle(120, 28 - oy, 78, 96 - oy, 162, 96 - oy, TFT_GREEN);
      img.fillRect(106, 96 - oy, 28, 58, TFT_GREEN);
      img.setTextDatum(textdatum_t::middle_center); img.setTextColor(TFT_WHITE); img.setFont(&fonts::Font4);
      img.drawString(LETTRES[langue][k], 120, 186 - oy);
      img.pushSprite(k == 0 ? (LGFX_Device*)&ecranG : (LGFX_Device*)&ecranD, 0, oy);
    }
  }
  delay(ECRAN_TEST_S * 1000);
}

void setup() {
  Serial.begin(115200);
  gpio_hold_dis((gpio_num_t)PIN_BL);
  randomSeed(esp_random());
  const esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  const bool reveilParPIR = cause == ESP_SLEEP_WAKEUP_EXT0 || cause == ESP_SLEEP_WAKEUP_GPIO;
  const bool reveil = reveilParPIR || cause == ESP_SLEEP_WAKEUP_TIMER;
  ledcAttach(PIN_BL, 5000, 8); luminosite(0);
  majNez(0, false);
  pinMode(PIN_RST, OUTPUT); digitalWrite(PIN_RST, LOW); delay(20); digitalWrite(PIN_RST, HIGH); delay(120);
  ecranG.init(); ecranD.init();
  ecranG.setRotation(ROTATION_G); ecranD.setRotation(ROTATION_D);
  img.setColorDepth(16); img.setPsram(false);
  for (int h : {240, 120, 80, 60, 40}) if (img.createSprite(240, h)) { BANDE = h; break; }    // le plus grand sprite possible
  charger();
  preparerStyle2();
  if (teinteIdx >= 0) choisirTeinte(teinteIdx);
  else if (teinteIdx == TEINTE_ARC) choisirArcEnCiel();
  else choisirRGB(teintePerso[0], teintePerso[1], teintePerso[2]);
  daPirPin();                                                          // DA: nur wenn in der App eingeschaltet (Pulldown)
  daTonDemarrer();                                                     // DA: serielle Leitung zum DFPlayer
  reseauDemarrer();
  paDemarrer();
  if (E.yeuxOn) {
    luminosite(E.lum);
    if (!reveil && ECRAN_TEST_S > 0) ecranTest();
  } else { ecranG.sleep(); ecranD.sleep(); }
  E.dernierPassage = millis();
  if (reveilParPIR) { E.prochainClign = millis() + 250; E.sourire = 1; }                 // réveil : petit air content
  Serial.printf(CREDIT_LIGNE " - " CREDIT_SITE "\n");
  Serial.printf("GlowEyes %s (%s, %lu MHz, %lu ko libres) : sprite 240x%d, batterie %d mV, WiFi maison %s, point d'accès %s\n", VERSION_RENNE, CARTE_NOM,
                (unsigned long)getCpuFrequencyMhz(), (unsigned long)(ESP.getFreeHeap() / 1024), BANDE, vbat_mV(), reseauConfigure() ? W.ssid.c_str() : "non", paActif() ? nomAppareil() : "non");
}

void loop() {
  static uint32_t dernier = 0, controleBatt = 0;
  reseauBoucle();
  daIoBoucle();                                                        // DA: geänderte Werte an ioBroker
  paBoucle();
  daWlanBoucle();                                                      // DA: Hotspot an/aus je nach Heim-WLAN
  majBoucle();
  if (paMiseAJour()) return;                                           // firmware en cours de réception : on ne dessine plus
  uint32_t t = millis();
  if (t - dernier < 33) return;                                        // ~30 images/s au plus
  dernier = t;
  programmeBoucle(t);
  daTonBoucle(t);                                                      // DA: ausstehende Befehle an den DFPlayer
  const bool seul = !reseauConfigure() && !paActif() && !batterieExterne();   // personne ne peut le joindre : veille profonde permise
                                                                       // (jamais sur batterie externe : elle se couperait faute de courant)
  float repos = 0;
#if PIN_PIR >= 0
  static bool passageAvant = false;
  bool passage = daPirAktiv() && digitalRead(PIN_PIR);                 // DA: Melder in der App schaltbar
  if (passage != passageAvant) { passageAvant = passage; publierPassage(passage); if (passage) daTonBewegung(); }   // DA: Ton bei Bewegung
  if (passage) {
    E.dernierPassage = t;
    if (E.endormi) { E.endormi = false; if (yeuxVisibles()) ouvrirYeux(); }  // quelqu'un passe : le renne se réveille
  }
  uint32_t calme = daPirAktiv() ? t - E.dernierPassage : 0;           // DA: ohne Melder kein Einschlafen
  if (calme > VEILLE_S * 1000UL - 6000) repos = min(0.6f, (calme - (VEILLE_S * 1000UL - 6000)) / 10000.f);  // s'assoupit
  if (calme > VEILLE_S * 1000UL && !E.endormi) {
    if (seul) dormir(true, programmeVoulu() == 0 ? secondesAvantAllumage() : 0);    // réveil par le détecteur
    bool avant = yeuxVisibles(); E.endormi = true;                     // joignable : reste éveillé, yeux fermés
    if (avant) fermerYeux();
  }
#endif
  if (seul && programmeVoulu() == 0 && !E.yeuxOn && !N.on)             // hors plage horaire : dort jusqu'au prochain allumage
    dormir(daPirAktiv(), secondesAvantAllumage());                   // DA: Wecken durch den Melder nur, wenn er an ist
  if (E.sourire > 0) E.sourire = max(0.f, E.sourire - 0.01f);
  if (daAkkuAktiv() && t - controleBatt > 60000) {                    // DA: Akkumessung in der App schaltbar
    controleBatt = t; int mV = vbat_mV(); publierBatterie(mV);
    if (mV < VBAT_COUPURE_MV) { Serial.println("batterie basse"); dormir(false); }
  }
  majNez(t, !E.endormi);
  if (daEcranAcces()) return;                                          // DA: Augen zeigen die Hotspot-Zugangsdaten
  if (!yeuxVisibles()) return;
  majArcEnCiel(t);
  majRegard2(t / 1000.f);
  daRollenBoucle(t);                                                   // DA: Augenrollen überschreibt den Blick
  majPaupieres(t, daMimik(t, repos));                                  // DA: Mimik (Brauen, Lidstellung)
  if (E.clinEnCours) {                                                 // clin d'œil : 120 ms fermeture, 180 ms tenu, 220 ms ouverture
    uint32_t d = t - E.tClin;
    if (d < 120) E.clin = lisse(d / 120.f); else if (d < 300) E.clin = 1;
    else if (d < 520) E.clin = 1 - lisse((d - 300) / 220.f); else { E.clin = 0; E.clinEnCours = false; }
  }
  dessiner(t);
  static uint32_t nImages = 0, tCompte = 0;
  extern float imagesParSeconde;                            // cadence affichée sur le port série toutes les 10 s
  if (++nImages, millis() - tCompte > 10000) { imagesParSeconde = nImages * 1000.f / (millis() - tCompte);
    Serial.printf("%.1f images/s (calcul %lu ms, envoi %lu ms par image)\n", nImages * 1000.f / (millis() - tCompte),
                  (unsigned long)(usCalc / 1000 / nImages), (unsigned long)(usEnvoi / 1000 / nImages)); usCalc = usEnvoi = 0; nImages = 0; tCompte = millis(); }
}
