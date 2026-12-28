// GlowEyes : point d'accès WiFi du renne + appli web de pilotage (portail captif). Inclus par main.cpp.
//   Se connecter au WiFi « GlowEyes » (mot de passe PA_MDP), la page s'ouvre toute seule,
//   sinon http://192.168.4.1. Avec le WiFi maison : http://gloweyes.local ou l'adresse IP du renne.
// Le point d'accès reste allumé PA_DUREE_MIN minutes après la mise sous tension ou le réveil,
// et tant qu'un téléphone y est connecté. Il coûte ≈ 80 mA : 0 = toujours allumé (renne sur secteur).
// Avec une batterie externe (réglage de l'appli), il reste toujours allumé : ce courant l'empêche de se couper.
// Avec le WiFi maison, l'appli reste joignable sur le réseau de la maison même quand le point d'accès est coupé.
#pragma once
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include "page_web.h"      // source lisible (sert aux vérifications à la compilation)
#include "page_web_gz.h"   // ce qui est réellement envoyé : la même page en gzip
// DA: renne_appli.h (Rentier-Foto der App, 16 KB) nicht mehr eingebunden: die App zeigt ein neutrales Gesicht
static_assert(creditContenu(PAGE_WEB, ">" CREDIT_AUTEUR "</a>") && creditContenu(PAGE_WEB, "href=\"" CREDIT_MW "\""),
              "Required Notice (LICENSE): the app footer must keep the 3DPrint My Idea credit / garder la mention 3DPrint My Idea en bas de l'appli");
#include "icone.h"

static WebServer srv(80);
static DNSServer dns;
static bool paOn = false, srvOn = false, majEnCours = false;
static uint32_t tDernierUsage = 0, tRedemarrer = 0;

bool paActif() { return paOn; }
int paClients() { return paOn ? WiFi.softAPgetStationNum() : 0; }
bool paMiseAJour() { return majEnCours; }

static void envoyerEtat() {
  JsonDocument d;
  d["nom"] = nomAppareil(); d["creature"] = CREATURES[PR.creature].nom; d["hote_local"] = nomReseau();
  d["langue"] = langue == 1 ? "fr" : langue == 2 ? "en" : langue == 3 ? "de" : "";   // DA: de
  JsonArray st = d["styles"].to<JsonArray>(); for (int i = 0; i < NB_STYLES; i++) st.add(STYLES[i]);
  JsonArray cr = d["creatures"].to<JsonArray>(); for (int i = 0; i < NB_CREATURES; i++) if (i < CREATURES_APPLI || i == PR.creature) cr.add(CREATURES[i].nom); d["version"] = VERSION_RENNE; d["credit"] = CREDIT_LIGNE; d["carte"] = CARTE_NOM; d["depot"] = DEPOT_GITHUB;
  remplirYeux(d["yeux"].to<JsonObject>());
  remplirNez(d["nez"].to<JsonObject>());
  remplirAnim(d["anim"].to<JsonObject>());
  remplirProg(d["prog"].to<JsonObject>());
  remplirReseau(d["reseau"].to<JsonObject>());
  JsonObject m = d["maj"].to<JsonObject>();
  m["derniere"] = M.derniere; m["notes"] = M.notes; m["erreur"] = M.erreur; m["dispo"] = majDisponible(); m["en_cours"] = M.enCours;
  JsonArray t = d["teintes"].to<JsonArray>();
  for (int i = 0; i < NB_TEINTES; i++) {
    JsonObject o = t.add<JsonObject>(); o["n"] = TEINTE_NOM[i];
    JsonArray c = o["c"].to<JsonArray>(); for (int k = 3; k < 6; k++) c.add(TEINTE_RGB[i][k]);
  }
  JsonArray e = d["effets"].to<JsonArray>(); for (int i = 0; i < NB_NEZ_EFFETS; i++) e.add(NEZ_EFFETS[i]);
  if (daAkkuAktiv()) d["batterie"] = vbat_mV();                       // DA: nur wenn in der App eingeschaltet
  d["ips"] = roundf(imagesParSeconde * 10) / 10; d["memoire"] = ESP.getFreeHeap(); d["bloc"] = heap_caps_get_largest_free_block(MALLOC_CAP_8BIT);   // diagnostic : RAM libre
  d["pa_min"] = batterieExterne() ? 0 : PA_DUREE_MIN; d["pa"] = paOn;
  daRemplirEtat(d["da"].to<JsonObject>());
  daRemplirSensoren(d["sensoren"].to<JsonObject>());                 // DA: Bewegungsmelder, Akkumessung
  daRemplirTon(d["ton"].to<JsonObject>());                           // DA: Ton bei Bewegung
  d["iobroker"] = daIoAn;                                            // DA: ioBroker-Themen
  d["id"] = ID;                                                       // DA: feste Geräte-ID (MAC-Ende) für den ioBroker-Adapter
  daRemplirFigure(d["figure"].to<JsonObject>());                      // DA: Figurenprofil                            // DA: Status der WLAN-Einrichtung
  String out; serializeJson(d, out);
  srv.sendHeader("Cache-Control", "no-store");
  srv.send(200, "application/json", out);
}

static bool lire(JsonDocument& d) {
  if (deserializeJson(d, srv.arg("plain"))) { srv.send(400, "text/plain", "JSON"); return false; }
  return true;
}

static void commande(void (*f)(JsonVariantConst)) {
  JsonDocument d; if (!lire(d)) return;
  f(d.as<JsonVariantConst>());
  envoyerEtat();
}

static void portail() {                                               // toute autre adresse : renvoi vers la page (portail captif)
  if (!paOn || srv.client().localIP() != WiFi.softAPIP()) { srv.send(404, "text/plain", "404"); return; }
  srv.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
  srv.send(302, "text/plain", "");
}

static void scanner() {                                               // réseaux WiFi visibles, du plus fort au plus faible
  int n = WiFi.scanNetworks(false, false);
  JsonDocument d; JsonArray a = d.to<JsonArray>();
  for (int i = 0; i < n; i++) {
    String s = WiFi.SSID(i); bool deja = false;
    if (!s.length()) continue;
    for (JsonVariant v : a) if (s == v.as<const char*>()) deja = true;
    if (!deja) a.add(s);
  }
  WiFi.scanDelete();
  String out; serializeJson(d, out); srv.send(200, "application/json", out);
}

static void demarrerServeur() {
  if (srvOn) return;
  srv.on("/", HTTP_GET, [] { srv.sendHeader("Cache-Control", "no-store"); srv.sendHeader("Content-Encoding", "gzip");
                               srv.send_P(200, "text/html", (const char*)PAGE_WEB_GZ, sizeof PAGE_WEB_GZ); });
  srv.on("/etat", HTTP_GET, envoyerEtat);
  srv.on("/icone.png", HTTP_GET, [] { srv.sendHeader("Cache-Control", "max-age=604800"); srv.send_P(200, "image/png", (const char*)ICONE_PNG, sizeof ICONE_PNG); });
  srv.on("/icone.svg", HTTP_GET, [] { srv.sendHeader("Cache-Control", "max-age=604800"); srv.send_P(200, "image/svg+xml", ICONE_SVG); });
  srv.on("/yeux", HTTP_POST, [] { commande(commandeYeux); });
  srv.on("/nez", HTTP_POST, [] { commande(commandeNez); });
  srv.on("/anim", HTTP_POST, [] { commande(commandeAnim); });
  srv.on("/figure", HTTP_POST, [] { commande(daCommandeFigure); });  // DA: Figurenprofil
  srv.on("/sensoren", HTTP_POST, [] { commande(daCommandeSensoren); });  // DA: Bewegungsmelder, Akkumessung
  srv.on("/ton", HTTP_POST, [] { commande(daCommandeTon); });          // DA: Ton bei Bewegung
  srv.on("/iobroker", HTTP_POST, [] { commande(daCommandeIo); });     // DA: ioBroker-Themen
  srv.on("/prog", HTTP_POST, [] { commande(commandeProg); });
  srv.on("/heure", HTTP_POST, [] { JsonDocument d; if (!lire(d)) return; reglerHeure((time_t)d["t"].as<uint32_t>()); envoyerEtat(); });
  srv.on("/langue", HTTP_POST, [] {                                   // {"l": "fr" | "en" | "de"} : langue du téléphone, pour l'écran de test
    JsonDocument d; if (!lire(d)) return;
    const char* l = d["l"] | ""; const uint8_t v = !strcmp(l, "fr") ? 1 : !strcmp(l, "en") ? 2 : !strcmp(l, "de") ? 3 : 0;   // DA: de
    if (v && v != langue) { langue = v; prefs.putUChar("langue", v); }
    srv.send(204);
  });
  srv.on("/cligner", HTTP_POST, [] { cligner(); srv.send(204); });
  srv.on("/clin", HTTP_POST, [] { clinDoeil(); srv.send(204); });
  srv.on("/rollen", HTTP_POST, [] { daAugenRollen(); srv.send(204); });   // DA: Augenrollen
  srv.on("/nicken", HTTP_POST, [] { daAugenNicken(); srv.send(204); });   // DA: Nicken
  srv.on("/scan", HTTP_GET, scanner);
  srv.on("/reseau", HTTP_POST, [] {                                   // nouveaux réglages : redémarrage dans 1,5 s
    JsonDocument d; if (!lire(d)) return;
    reseauSauver(d.as<JsonVariantConst>()); srv.send(200, "text/plain", "OK"); tRedemarrer = millis() | 1;
  });
  srv.on("/maj/verifier", HTTP_POST, [] { majVerifier(); envoyerEtat(); });
  srv.on("/maj/installer", HTTP_POST, [] { majDemander(); srv.send(202, "text/plain", "OK"); });
  srv.on("/maj", HTTP_POST, [] {                                      // firmware envoyé depuis le navigateur
    bool ok = !Update.hasError();
    srv.sendHeader("Connection", "close");
    srv.send(200, "text/plain", ok ? "OK" : Update.errorString());
    if (ok) { delay(500); ESP.restart(); }
    majEnCours = false;
    progressionFin(false);
  }, [] {
    HTTPUpload& u = srv.upload();
    if (u.status == UPLOAD_FILE_START) { majEnCours = true; progressionDebut(); Update.begin(UPDATE_SIZE_UNKNOWN); }
    else if (u.status == UPLOAD_FILE_WRITE) {
      Update.write(u.buf, u.currentSize);
      const int total = srv.clientContentLength();                     // taille de l'envoi (le fichier + quelques en-têtes)
      if (total > 0) progression(min(99LL, u.totalSize * 100LL / total));
    }
    else if (u.status == UPLOAD_FILE_END) { if (Update.end(true)) progressionFin(true); }
    else if (u.status == UPLOAD_FILE_ABORTED) { Update.abort(); majEnCours = false; progressionFin(false); }
  });
  srv.onNotFound(portail);
  srv.begin();
  srvOn = true;
}

void paDemarrer() {
#if PA_ACTIF
  WiFi.softAP(nomAppareil(), daMotDePassePA(), 6, 0, 4);              // DA: Passwort pro Gerät statt PA_MDP (da_wlan.h)
  delay(100);
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 4, 2)
  WiFi.AP.enableDhcpCaptivePortal();                                 // option DHCP 114 : le téléphone ouvre la page dès la connexion
#endif
  dns.setErrorReplyCode(DNSReplyCode::NoError);
  dns.start(53, "*", WiFi.softAPIP());
  if (!reseauConfigure()) MDNS.begin(nomReseau().c_str());                    // avec le WiFi maison, ArduinoOTA le lance déjà
  paOn = true; tDernierUsage = millis();
  if (batterieExterne()) WiFi.setSleep(false);
  Serial.printf("point d'accès %s : http://%s\n", nomAppareil(), WiFi.softAPIP().toString().c_str());
#endif
  if (paOn || reseauConfigure()) demarrerServeur();
  if (paOn && !reseauConfigure()) MDNS.addService("http", "tcp", 80);
}

void paArreter() {
  if (!paOn) return;
  dns.stop();
  WiFi.softAPdisconnect(true);
  paOn = false;
  if (!reseauConfigure()) { srv.stop(); srvOn = false; MDNS.end(); WiFi.mode(WIFI_OFF); }
  Serial.println("point d'accès coupé");
}

void paBoucle() {
  if (tRedemarrer && millis() - tRedemarrer > 1500) ESP.restart();
  if (paOn) {
    dns.processNextRequest();
    if (WiFi.softAPgetStationNum() > 0) tDernierUsage = millis();
    if (PA_DUREE_MIN > 0 && !batterieExterne() && millis() - tDernierUsage > PA_DUREE_MIN * 60000UL) paArreter();
  }
  if (srvOn) srv.handleClient();
}
