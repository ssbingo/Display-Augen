// Réglages du renne aux yeux animés. Tout ce qui se change sans toucher au code est ici.
#pragma once
#include "da_config.h"   // DA: eigene Einstellungen (Display-Augen), überschreiben die Werte unten

// ---- Câblage ------------------------------------------------------------------------
// Les deux écrans partagent SCL, SDA, DC, RST, BLK, VCC et GND ; seul CS est séparé.
// La carte se choisit dans platformio.ini (env supermini, xiao_c3, xiao_s3 ou esp32).
#if defined(CARTE_XIAO_C3)             // Seeed XIAO ESP32-C3 : chargeur de batterie intégré (≈ 380 mA)
#define CARTE_NOM  "xiao_c3"
#define PIN_SCLK    8   // D8
#define PIN_MOSI   10   // D10
#define PIN_DC      5   // D3
#define PIN_RST     6   // D4
#define PIN_CS_G   21   // D6
#define PIN_CS_D   20   // D7
#define PIN_BL      7   // D5
#define PIN_NEZ     2   // D0
#define PIN_PIR    -1   // 4 (D2) si un AM312 est branché
#define PIN_VBAT   -1   // 3 (D1) si le pont 220k/220k de mesure batterie est câblé
#elif defined(CARTE_XIAO_S3)           // Seeed XIAO ESP32-S3 : chargeur intégré lent (≈ 100 mA), plutôt pour une petite LiPo
#define CARTE_NOM  "xiao_s3"
#define PIN_SCLK    7   // D8
#define PIN_MOSI    9   // D10
#define PIN_DC      4   // D3
#define PIN_RST     5   // D4
#define PIN_CS_G    2   // D1
#define PIN_CS_D    3   // D2
#define PIN_BL      6   // D5
#define PIN_NEZ    43   // D6
#ifndef PIN_PIR   // DA: Trägerplatine setzt PIR/Akku in da_config.h
#define PIN_PIR    -1   // 44 (D7) si un AM312 est branché
#endif
#ifndef PIN_VBAT  // DA:
#define PIN_VBAT   -1   // 1 (D0) si le pont 220k/220k de mesure batterie est câblé
#endif
#elif defined(CARTE_ESP32)             // ESP32 classique (DevKit 30/38 broches, WROOM) + module de charge TP4056
#define CARTE_NOM  "esp32"
#define PIN_SCLK   18
#define PIN_MOSI   23
#define PIN_DC     16
#define PIN_RST    17
#define PIN_CS_G    5
#define PIN_CS_D   22
#define PIN_BL      4
#define PIN_NEZ    13
#define PIN_PIR    -1   // 27 si un AM312 est branché
#define PIN_VBAT   -1   // 34 si le pont 100k/100k de mesure batterie est câblé
#else                                  // ESP32-S3 Super Mini ou toute carte ESP32-S3 (+ module de charge TP4056)
#define CARTE_NOM  "supermini"
#define PIN_SCLK   12   // SCL des deux écrans
#define PIN_MOSI   11   // SDA des deux écrans
#define PIN_DC      4
#define PIN_RST     5
#define PIN_CS_G   10   // écran de l'œil gauche (gauche du renne)
#define PIN_CS_D    9   // écran de l'œil droit
#define PIN_BL      6   // BLK / BL des deux écrans (rétroéclairage, PWM)
#define PIN_PIR    -1   // 7 si un détecteur AM312 est branché (réveil au passage), -1 sinon
#define PIN_VBAT   -1   // 1 si le pont 100k/100k de mesure batterie est câblé, -1 sinon
#define PIN_NEZ     2   // DIN de la LED WS2812B du nez (résistance 330 Ω en série), -1 sans nez lumineux
#endif

// ---- Écrans ------------------------------------------------------------------------
#define SPI_FREQ        40000000   // 80000000 possible si les fils font moins de 10 cm
#define ENVOI_COMMUN    1          // 1 : une seule image envoyée aux deux écrans à la fois (miroir fait par l'écran droit) ;
                                   // 0 : deux envois, miroir calculé (si l'œil droit affiche n'importe quoi)
#define ROTATION_G      2          // 0..3, par quart de tour : régler avec l'écran de test
#define ROTATION_D      2          // (flèche verte vers le haut de la tête)
#define SENS_G          1          // 1 / -1 : inverser si la pupille part vers l'arrière quand elle devrait aller devant
#define SENS_D         -1
#define LUMINOSITE      190        // 0..255
#define LOGO_S          2          // durée du logo 3DPrint My Idea avant l'écran de test
#define ECRAN_TEST_S    4          // durée de l'écran de test à la mise sous tension (0 = aucun)

// ---- Yeux --------------------------------------------------------------------------------
// Œil réaliste : iris texturé qui glisse sur un blanc d'œil fixe, reflets de cornée, paupières à bord arrondi.
// Textures : outils/oeil_realiste.py puis outils/exporter_textures.py (régénère src/textures_oeil.h)
#define ARC_YEUX_MS     20000      // mode arc-en-ciel des yeux : durée d'un tour de couleurs (ms)
#define TEINTE_YEUX     0          // premier démarrage : 0 brun, 1 noisette, 2 vert, 3 bleu, 4 gris, 5 violet, 6 rose, 7 or, 8 noir (DA:)
#define STYLE_YEUX      0          // premier démarrage : 0 réaliste, 1 manga, 2 chibi
#define CARACTERE       1          // premier démarrage : 0 calme, 1 normal, 2 vif (vivacité du regard et des clignements)

// ---- Nez lumineux (valeurs du premier démarrage, modifiables ensuite dans Home Assistant) ---------
#define NEZ_ALLUME      1
#define NEZ_COULEUR_R   255
#define NEZ_COULEUR_V   12
#define NEZ_COULEUR_B   0
#define NEZ_LUMINOSITE  140        // 0..255 (rouge plein = 12 mA environ)
#define NEZ_EFFET       1          // 0 fixe, 1 pulsation, 2 clignote, 3 scintille, 4 arc-en-ciel

// ---- GlowEyes : point d'accès WiFi + appli web de pilotage (web.h) ---------------------
#define PA_ACTIF        1            // 0 = pas de point d'accès
#define PA_NOM          "GlowEyes"   // nom au premier démarrage (WiFi du point d'accès, titre de l'appli) ; se change dans l'appli
#define CREATURE        0            // créature au premier démarrage : 0 renne, 1 lapin ; se change dans l'appli
#define CREATURES_APPLI 1            // créatures proposées dans l'appli (les premières de la liste) ; le choix est masqué s'il n'y en a qu'une
#define PA_MDP          "gloweyes"   // DA: nicht mehr benutzt, Passwort pro Gerät (src/da_wlan.h) ; 8 caractères minimum ; "" = WiFi ouvert (déconseillé : n'importe quel voisin pilote le renne)
#define BATTERIE_EXTERNE 1          // 1 = alimenté par une batterie externe USB (power bank) : réglable aussi dans l'appli
                                     // jamais de veille profonde ni de point d'accès coupé, sinon la batterie se coupe (courant trop faible)
#define PA_DUREE_MIN    20           // coupé après 20 min sans téléphone connecté (≈ 80 mA économisés) ; 0 = toujours allumé
                                     // pour le rallumer : éteindre / rallumer le renne, ou un passage devant l'AM312

// ---- Réseau maison + Home Assistant (réglés dans l'appli ; src/secrets.h facultatif pour pré-remplir) ---
#define NOM_RESEAU      "gloweyes"   // nom sur le réseau : http://gloweyes.local, OTA pio run -t upload --upload-port gloweyes.local
#ifndef VERSION_RENNE                // le workflow de publication la donne depuis l'étiquette Git (v1.4 -> "1.4")
#define VERSION_RENNE   "1.9"
#endif
#ifndef DEPOT_GITHUB                 // DA: in da_config.h auf das eigene Repo gesetzt
#define DEPOT_GITHUB    "3DPrintMyIdea/GlowEyes"   // mises à jour en ligne : releases de ce dépôt ("" = aucune)
#endif

// ---- Programmation horaire ----------------------------------------------------------------
#define NB_PLAGES       6
#define FUSEAU          "CET-1CEST,M3.5.0,M10.5.0/3"   // France (heure d'été comprise) ; réglable dans l'appli

// ---- Économie d'énergie --------------------------------------------------------------
#define VEILLE_S        90         // avec PIR : s'endort après ce délai sans passage (veille profonde si ni réseau maison
                                   // ni point d'accès allumé ; sinon yeux et nez éteints mais toujours joignable)
#define VBAT_COUPURE_MV 3400       // avec mesure batterie : ferme les yeux et dort sous ce seuil
