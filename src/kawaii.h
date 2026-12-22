// Styles d'yeux « manga » (A.style 1) et « chibi » (A.style 2) : formes vectorielles calculées au pixel, antialiasées,
// sans texture (même dessin que outils/kawaii_planche.py). Inclus par main.cpp, après le rendu réaliste.
//   manga : blanc d'œil, grand iris ovale en dégradé (sombre en haut, clair en bas), pupille, gros reflets
//   chibi : œil sombre et brillant qui remplit la fenêtre, lueur colorée en bas, reflets et étincelle
// Expressions : « ^ ^ » quand il est content (réveil), clin d'œil = œil gauche en « ^ » et cœur dans l'œil droit.
// Calcul en entiers (le C3 n'a pas de flottant matériel) ; chaque forme commence par un test de boîte.
#pragma once
void couleurYeux(uint8_t* c);

// Ellipse antialiasée : couverture 0..256 du pixel (x, y). e = (dx/rx)² + (dy/ry)², 65536 au bord.
struct Ell { int16_t cx, cy, bx, by, rm; int32_t kx, ky; };
static void ellInit(Ell& e, int cx, int cy, int rx, int ry) {
  e.cx = cx; e.cy = cy; e.bx = 2 * rx + 4; e.by = 2 * ry + 4; e.rm = (rx + ry) / 2;
  e.kx = 4194304 / (rx * rx); e.ky = 4194304 / (ry * ry);
}
static inline int ellE(const Ell& e, int dx2, int dy2) { return (dx2 * dx2 * e.kx + dy2 * dy2 * e.ky) >> 8; }
static inline int ellCov(const Ell& e, int x, int y) {
  const int dx2 = 2 * (x - e.cx) + 1, dy2 = 2 * (y - e.cy) + 1;
  if (dx2 > e.bx || dx2 < -e.bx || dy2 > e.by || dy2 < -e.by) return 0;
  const int d4 = ((ellE(e, dx2, dy2) - 65536) * e.rm) >> 15;          // distance au bord, en quarts de pixel
  return d4 <= -2 ? 256 : d4 >= 2 ? 0 : 128 - d4 * 64;
}
static inline void mel(int& r, int& g, int& b, int cr, int cg, int cb, int a) {   // a : 0..256
  r += (cr - r) * a >> 8; g += (cg - g) * a >> 8; b += (cb - b) * a >> 8;
}
static inline int couvLigne(int d4) { return d4 <= -2 ? 256 : d4 >= 2 ? 0 : 128 - d4 * 64; }

static const int KW_RY_MAX = 106;
struct Kawaii {
  uint8_t chibi, content, coeur;
  int sens, ix, iy, yh4, yb4;
  Ell scl, iris, contour, pup, lobeG, lobeD, hl1, hl2;
  int cx0, cy0, hk;                       // cœur : centre, taille
  int sx, sy, etoile;                     // étincelle
  uint8_t paup[3], cil[3], blanc[3], cont[3], pupc[3], coeurc[3];
  uint8_t ir[2 * KW_RY_MAX + 1][3];       // couleur de l'iris par ligne (dégradé vertical)
  int iy0, nIr;
} K;

static void degrade(int n, const uint8_t* h, const uint8_t* m, const uint8_t* b) {   // haut -> milieu (55 %) -> bas
  for (int v = 0; v < n; v++) {
    const int t = v * 256 / (n - 1);
    for (int i = 0; i < 3; i++)
      K.ir[v][i] = t < 141 ? h[i] + (m[i] - h[i]) * t / 141 : m[i] + (b[i] - m[i]) * (t - 141) / 115;
  }
}

// ^ : arc épais à bouts ronds (sourire des yeux) + joue rosée
static inline int couvArc(int x, int y) {
  const int dx2 = 2 * (x - 120) + 1, dy2 = 2 * (y - 155) + 1, R = 71;
  int c = 0;
  if (dy2 < 0 && (dx2 < 0 ? -dx2 : dx2) * 342 < -dy2 * 940) {           // partie haute de l'arc (de 200° à 340°)
    const int dr4 = ((dx2 * dx2 + dy2 * dy2) - 4 * R * R) / (2 * R);   // écart au rayon, en quarts de pixel
    c = couvLigne((dr4 < 0 ? -dr4 : dr4) - 30);                        // demi-épaisseur 7,5 px
  }
  for (int k = -1; k <= 1; k += 2) {                                   // bouts ronds, pile aux extrémités de l'arc
    const int ex2 = 2 * (x - (120 + k * 67)) + 1, ey2 = 2 * (y - 131) + 1;
    if (ex2 > 20 || ex2 < -20 || ey2 > 20 || ey2 < -20) continue;
    const int d2 = ex2 * ex2 + ey2 * ey2;                              // (2 x distance)²
    c = max(c, d2 < 196 ? 256 : d2 > 256 ? 0 : (256 - d2) * 256 / 60);
  }
  return c;
}

static void IRAM_ATTR bandeKawaii(uint16_t* buf, int oy, int fin) {
  const int yh4 = K.yh4, yb4 = K.yb4, LASH = 48;                        // trait de cils : 12 px
  for (int y = oy; y < fin; y++) {
    uint16_t* ligne = buf + (y - oy) * 240;
    const int yc4 = 4 * y + 2;
    const int v = y - K.iy0; const bool vIr = (unsigned)v < (unsigned)K.nIr;
    for (int x = XA[y], xb = XB[y]; x < xb; x++) {
      int r, g, b;
      if (K.content) {                                                 // « ^ ^ »
        r = K.paup[0]; g = K.paup[1]; b = K.paup[2];
        if (y > 180) {                                                 // joue rosée, très douce
          const int dx2 = 2 * (x - 120) + 1, dy2 = 2 * (y - 214) + 1;
          const int e = (dx2 * dx2 * 856 + dy2 * dy2 * 7282) >> 8;     // rx 70, ry 24
          if (e < 65536) mel(r, g, b, 255, 130, 150, (65536 - e) * 90 >> 16);
        }
        const int a = couvArc(x, y);
        if (a) mel(r, g, b, K.cil[0], K.cil[1], K.cil[2], a);
        ligne[x] = pk(r, g, b); continue;
      }
      const int p4 = PROF4[x], eh4 = yh4 - p4, eb4 = yb4 + p4;
      const int qh = eh4 - yc4, qb = yc4 - eb4;                        // > 0 : au-dessus du bord haut / sous le bord bas
      if (qh > LASH + 2 || qb > 2) { ligne[x] = pk(K.paup[0], K.paup[1], K.paup[2]); continue; }
      // contenu de l'œil, découpé par son contour : l'iris ne déborde jamais sur la paupière quand il regarde en bas
      const int as = ellCov(K.scl, x, y);
      r = K.blanc[0]; g = K.blanc[1]; b = K.blanc[2];
      int ai = 0;
      if (as) {
      if (!K.chibi) { const int a = ellCov(K.contour, x, y); if (a) mel(r, g, b, K.cont[0], K.cont[1], K.cont[2], a); }
      if (vIr) { ai = ellCov(K.iris, x, y); if (ai) mel(r, g, b, K.ir[v][0], K.ir[v][1], K.ir[v][2], ai); }
      if (K.coeur) {                                                   // pupille en cœur : deux lobes + pointe
        int a = max(ellCov(K.lobeG, x, y), ellCov(K.lobeD, x, y));
        const int dx = x - K.cx0, dy = y - K.cy0;
        const int adx = dx < 0 ? -dx : dx;
        if (dy * 1000 >= 154 * K.hk) {                                  // pointe : côtés à 45° tangents aux lobes
          if (dy < K.hk) a = max(a, couvLigne((adx + dy - K.hk * 957 / 1000) * 181 >> 6));   // distance au côté, en quarts
        } else if (dy * 5 > -K.hk && adx * 100 < 45 * K.hk) a = 256;    // entre les lobes

        if (a) mel(r, g, b, K.coeurc[0], K.coeurc[1], K.coeurc[2], a);
      } else if (!K.chibi) { const int a = ellCov(K.pup, x, y); if (a) mel(r, g, b, K.pupc[0], K.pupc[1], K.pupc[2], a); }
      { const int a = max(ellCov(K.hl1, x, y), ellCov(K.hl2, x, y)); if (a) mel(r, g, b, 255, 255, 255, a); }
      if (K.etoile) {                                                  // étincelle à 4 branches (deux losanges fins)
        const int dx = x - K.sx, dy = y - K.sy, ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
        if (ax < 16 && ay < 16) {
          const int d1 = (ax * 14 + ay * 4 - 56) * 4 / 15, d2 = (ax * 4 + ay * 14 - 56) * 4 / 15;
          const int a = max(couvLigne(d1), couvLigne(d2));
          if (a) mel(r, g, b, 255, 255, 255, a);
        }
      }
      }
      if (as < 256) { mel(r, g, b, K.paup[0], K.paup[1], K.paup[2], 256 - as); ai = ai * as >> 8; }
      if (qh > -92 && !K.chibi) {                                       // ombre douce sous les cils
        const int s = -qh; if (s >= 0 && s < 92) { const int o = 128 + (OMBRE[s] >> 1); r = r * o >> 8; g = g * o >> 8; b = b * o >> 8; }
      }
      if (qh > -2) {                                                   // trait de cils (antialiasé des deux côtés)
        mel(r, g, b, K.cil[0], K.cil[1], K.cil[2], couvLigne(-qh));
        if (qh > LASH - 2) mel(r, g, b, K.paup[0], K.paup[1], K.paup[2], couvLigne(LASH - qh));
      }
      if (qb > -2) mel(r, g, b, K.paup[0], K.paup[1], K.paup[2], couvLigne(-qb));
      if (ai) {                                                        // tramage du dégradé : pas de bandes en 16 bits
        static const uint8_t BAYER[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
        const int dt = BAYER[(y & 3) * 4 + (x & 3)];
        r = min(255, r + (dt >> 1)); g = min(255, g + (dt >> 2)); b = min(255, b + (dt >> 1));
      }
      ligne[x] = pk(r, g, b);
    }
  }
  daBrauenBande(buf, oy, fin);                                         // DA: Brauen (da_mimik.h)
}

// Prépare une image (un œil) : sens comme le rendu réaliste (l'avant, vers le nez, est à -x quand sens > 0)
static void preparerKawaii(int sens, float haut, float bas, bool content, bool coeur) {
  const DaFigure& cr = daFig;                                          // DA: Lidfarbe aus dem Figurenprofil
  K.chibi = A.style == 2; K.content = content; K.coeur = coeur; K.sens = sens;
  memcpy(K.paup, cr.paup, 3);
  const uint8_t cil[3] = {40, 26, 30}; memcpy(K.cil, cil, 3);
  uint8_t t[3]; couleurYeux(t);
  if (content) return;
  K.ix = 120 - sens * lroundf(E.gx); K.iy = 120 + lroundf(E.gy) + 6;
  const float pupk = R2.pup / 46.f;
  ellInit(K.scl, 120, 120, 112, 112);
  if (!K.chibi) {
    const uint8_t bl[3] = {250, 248, 244}; memcpy(K.blanc, bl, 3);
    const uint8_t pc[3] = {16, 10, 14};
    for (int i = 0; i < 3; i++) { K.cont[i] = t[i] * 12 / 100; K.pupc[i] = pc[i]; K.coeurc[i] = pc[i]; }
    ellInit(K.iris, K.ix, K.iy, 74, 90); ellInit(K.contour, K.ix, K.iy, 78, 94);
    ellInit(K.pup, K.ix, K.iy, lroundf(34 * pupk), lroundf(40 * pupk));
    uint8_t h[3], m[3], bb[3];
    for (int i = 0; i < 3; i++) { h[i] = t[i] * 18 / 100; m[i] = t[i]; bb[i] = min(255, t[i] * 17 / 10 + 14); }
    K.nIr = 2 * 90 + 1; K.iy0 = K.iy - 90; degrade(K.nIr, h, m, bb);
    K.hk = 46; K.etoile = coeur;
  } else {
    const uint8_t bl[3] = {20, 16, 26}; memcpy(K.blanc, bl, 3);
    for (int i = 0; i < 3; i++) K.coeurc[i] = min(255, t[i] * 19 / 10 + 20);
    ellInit(K.iris, K.ix, K.iy, 96, 104);
    const uint8_t h[3] = {10, 8, 14}, m[3] = {18, 14, 24}; uint8_t bb[3];
    for (int i = 0; i < 3; i++) bb[i] = min(255, t[i] * 15 / 10 + 10);
    K.nIr = 2 * 104 + 1; K.iy0 = K.iy - 104; degrade(K.nIr, h, m, bb);
    K.hk = 58; K.etoile = 1;
  }
  K.cx0 = K.ix; K.cy0 = K.iy + 4;
  ellInit(K.lobeG, K.cx0 - K.hk * 45 / 100, K.cy0 - K.hk / 5, K.hk / 2, K.hk / 2);
  ellInit(K.lobeD, K.cx0 + K.hk * 45 / 100, K.cy0 - K.hk / 5, K.hk / 2, K.hk / 2);
  ellInit(K.hl1, K.ix + 26 * sens, K.iy - 40, 30, 24);                 // gros reflet, du côté opposé au nez
  ellInit(K.hl2, K.ix - 30 * sens, K.iy + 34, 12, 12);
  K.sx = K.ix - 40 * sens; K.sy = K.iy - 52;
  K.yh4 = lroundf(4 * (42 + haut * 200 + 0.35f * E.gy)); K.yb4 = lroundf(4 * (250 - bas * 70));
}

void dessinerKawaii(float t) {
  tCalc0 = micros();
  const bool content = E.sourire > 0.55f;
  const float bas = 0.25f * E.paupiere + 0.4f * E.sourire;
  if (E.clin > 0 || daBrauenSepare()) {                               // clin d'œil : l'œil gauche se ferme en « ^ », cœur à droite
    preparerKawaii(SENS_G, daHaut(0, max(E.paupiere, E.clin)), bas + 0.3f * E.clin, content || E.clin > 0.6f, false);
    daBrauenOeil(0, SENS_G);                                           // DA: Brauen (da_mimik.h)
    envoyerImage(SENS_G, &ecranG, false, bandeKawaii);
    tCalc0 = micros();
    preparerKawaii(sensD(), daHaut(1, E.paupiere), bas, content, E.clin > 0.15f);
    daBrauenOeil(1, sensD());                                          // DA
    envoyerImage(sensD(), &ecranD, false, bandeKawaii);
  } else {
    preparerKawaii(SENS_G, E.paupiere, bas, content, false);
    daBrauenOeil(0, SENS_G);                                           // DA
    envoyerImage(SENS_G, &ecranG, true, bandeKawaii);
  }
}
