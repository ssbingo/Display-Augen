// WiFi maison + MQTT (découverte automatique dans Home Assistant) + heure Internet + mise à jour par le WiFi (ArduinoOTA).
// Tout se règle dans l'appli GlowEyes (section « Réseau maison & Home Assistant ») et reste en mémoire.
// src/secrets.h (facultatif, modèle secrets_exemple.h) donne seulement les valeurs du premier démarrage.
//
// Entités créées dans HA (appareil « GlowEyes ») :
//   light Yeux     allumer / éteindre, luminosité, couleur libre, effets = teintes (brun, bleu, rose, violet…)
//   light Nez      allumer / éteindre, luminosité, couleur, effets (fixe, pulsation, clignote, scintille, arc-en-ciel)
//   button Cligner, button Clin d'œil
//   select Style des yeux, number Vivacité / Amplitude / Clignements
//   switch Programmation horaire, update Firmware (mise à jour depuis GitHub)
//   binary_sensor Passage (si PIN_PIR), sensor Batterie (si PIN_VBAT)
#pragma once
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#if __has_include("secrets.h")
#include "secrets.h"
#endif
#ifndef WIFI_SSID
#define WIFI_SSID ""
#endif
#ifndef WIFI_MDP
#define WIFI_MDP ""
#endif
#ifndef MQTT_HOTE
#define MQTT_HOTE ""
#endif
#ifndef MQTT_PORT
#define MQTT_PORT 1883
#endif
#ifndef MQTT_UTIL
#define MQTT_UTIL ""
#endif
#ifndef MQTT_MDP
#define MQTT_MDP ""
#endif

struct { String ssid, mdp, hote, util, mqmdp; uint16_t port = MQTT_PORT; bool batExt = BATTERIE_EXTERNE; } W;
bool batterieExterne() { return W.batExt; }
static WiFiClient wifiClient;
static PubSubClient mqtt(wifiClient);
static String ID, BASE;
static uint32_t tEssai = 0, tPerte = 0, tRelance = 0;
static bool otaPret = false, staEnPause = false;

int paClients();                                         // web.h
void majDemander();                                      // maj.h
void remplirMaj(JsonObject d);

bool reseauConfigure() { return W.ssid.length() > 0; }
bool reseauConnecte() { return WiFi.status() == WL_CONNECTED; }
bool mqttConnecte() { return mqtt.connected(); }

void reseauCharger() {
  W.ssid = prefs.getString("w_ssid", WIFI_SSID); W.mdp = prefs.getString("w_mdp", WIFI_MDP);
  W.hote = prefs.getString("m_hote", MQTT_HOTE); W.port = prefs.getUShort("m_port", MQTT_PORT);
  W.util = prefs.getString("m_util", MQTT_UTIL); W.mqmdp = prefs.getString("m_mdp", MQTT_MDP);
  W.batExt = prefs.getBool("alim_ext", BATTERIE_EXTERNE);
  PR.nom = prefs.getString("nom", PA_NOM); PR.creature = prefs.getUChar("creature", CREATURE) % NB_CREATURES;
}

// {"ssid", "mdp", "hote", "port", "util", "mqmdp", "bat_ext", "nom", "creature"} : un mot de passe absent ou vide garde l'ancien ; "ssid": "" oublie le WiFi
void reseauSauver(JsonVariantConst d) {
  if (d["ssid"].is<const char*>()) { String s = d["ssid"].as<const char*>(); if (s != W.ssid) W.mdp = ""; W.ssid = s; }
  if (d["mdp"].is<const char*>() && strlen(d["mdp"])) W.mdp = d["mdp"].as<const char*>();
  if (d["hote"].is<const char*>()) W.hote = d["hote"].as<const char*>();
  if (d["port"].is<int>()) W.port = d["port"];
  if (d["util"].is<const char*>()) W.util = d["util"].as<const char*>();
  if (d["mqmdp"].is<const char*>() && strlen(d["mqmdp"])) W.mqmdp = d["mqmdp"].as<const char*>();
  if (d["bat_ext"].is<bool>()) W.batExt = d["bat_ext"];
  if (d["nom"].is<const char*>()) { String n = d["nom"].as<const char*>(); n.trim(); if (n.length() && n.length() <= 24) PR.nom = n; }
  if (d["creature"].is<int>()) PR.creature = constrain(d["creature"].as<int>(), 0, NB_CREATURES - 1);
  prefs.putString("nom", PR.nom); prefs.putUChar("creature", PR.creature);
  prefs.putString("w_ssid", W.ssid); prefs.putString("w_mdp", W.mdp); prefs.putString("m_hote", W.hote);
  prefs.putUShort("m_port", W.port); prefs.putString("m_util", W.util); prefs.putString("m_mdp", W.mqmdp);
  prefs.putBool("alim_ext", W.batExt);
}

void remplirReseau(JsonObject d) {                       // jamais les mots de passe
  d["ssid"] = W.ssid; d["mdp_ok"] = W.mdp.length() > 0; d["connecte"] = reseauConnecte();
  d["ip"] = reseauConnecte() ? WiFi.localIP().toString() : "";
  d["hote"] = W.hote; d["port"] = W.port; d["util"] = W.util; d["mqmdp_ok"] = W.mqmdp.length() > 0;
  d["mqtt"] = mqtt.connected(); d["bat_ext"] = W.batExt;
}

// ------------------------------------------------------------------ MQTT
static void publier(const String& sujet, JsonDocument& d, bool retenu = true) {
  String s; serializeJson(d, s); mqtt.publish(sujet.c_str(), s.c_str(), retenu);
}

static void appareil(JsonDocument& d, const char* nom, const char* cle) {
  d["name"] = nom; d["uniq_id"] = "gloweyes_" + ID + "_" + cle; d["obj_id"] = String("gloweyes_") + cle;
  d["avty_t"] = BASE + "/dispo";
  JsonObject dev = d["dev"].to<JsonObject>();
  dev["ids"].to<JsonArray>().add("gloweyes_" + ID);
  dev["name"] = nomAppareil(); dev["mdl"] = String("Display-Augen ") + CARTE_NOM;   // DA: Figur statt Kreatur dev["mf"] = CREDIT_AUTEUR; dev["sw"] = VERSION_RENNE;
}

static void effacerAncien(const char* type, const char* cle) {        // entité de l'ancien nom GlowDeer (avant 1.5)
  mqtt.publish((String("homeassistant/") + type + "/glowdeer_" + ID + "/" + cle + "/config").c_str(), "", true);
}

static void annoncer(const char* type, const char* cle, JsonDocument& d) {
  effacerAncien(type, cle);
  publier(String("homeassistant/") + type + "/gloweyes_" + ID + "/" + cle + "/config", d);
}

static void annoncerLumiere(const char* nom, const char* cle, const char* const* effets, int n, bool perso, const char* icone) {
  JsonDocument d; appareil(d, nom, cle);
  d["schema"] = "json"; d["cmd_t"] = BASE + "/" + cle + "/set"; d["stat_t"] = BASE + "/" + cle;
  d["brightness"] = true; d["supported_color_modes"].to<JsonArray>().add("rgb"); d["icon"] = icone;
  d["effect"] = true; JsonArray e = d["effect_list"].to<JsonArray>();
  for (int i = 0; i < n; i++) e.add(effets[i]);
  if (perso) { e.add("arc-en-ciel"); e.add("personnalisée"); }
  annoncer("light", cle, d);
}

static void annoncerBouton(const char* nom, const char* cle, const char* icone) {
  JsonDocument d; appareil(d, nom, cle); d["cmd_t"] = BASE + "/" + cle; d["icon"] = icone;
  annoncer("button", cle, d);
}

static void retirer(const char* type, const char* cle) {               // entité d'une ancienne version : effacée de Home Assistant
  effacerAncien(type, cle);
  mqtt.publish((String("homeassistant/") + type + "/gloweyes_" + ID + "/" + cle + "/config").c_str(), "", true);
}

void etatYeux() { if (!mqtt.connected()) return; JsonDocument d; remplirYeux(d.to<JsonObject>()); publier(BASE + "/yeux", d); }
void etatNez() { if (!mqtt.connected()) return; JsonDocument d; remplirNez(d.to<JsonObject>()); publier(BASE + "/nez", d); }
void etatAnim() { if (!mqtt.connected()) return; JsonDocument d; remplirAnim(d.to<JsonObject>()); publier(BASE + "/anim", d); }
void etatProg() { if (mqtt.connected()) mqtt.publish((BASE + "/prog").c_str(), P.actif ? "ON" : "OFF", true); }
void etatMaj() { if (!mqtt.connected()) return; JsonDocument d; remplirMaj(d.to<JsonObject>()); publier(BASE + "/maj", d); }

void publierPassage(bool p) { if (mqtt.connected()) mqtt.publish((BASE + "/passage").c_str(), p ? "ON" : "OFF", true); }
void publierBatterie(int mV) { if (mqtt.connected() && mV > 0) mqtt.publish((BASE + "/batterie").c_str(), String(mV / 1000.f, 2).c_str(), true); }

void daFigureAnnoncer();                                               // DA: da_figure_web.h
bool daFigureRecu(const String& sujet, const String& v);
void daSensorenAnnoncer();                                             // DA: da_sensoren_web.h
bool daSensorenRecu(const String& sujet, const String& v);
void daAugenRollen();                                                  // DA: da_rollen.h
void daAugenNicken();
void daTonAnnoncer();                                                  // DA: da_ton_web.h
bool daTonRecu(const String& sujet, const String& v);
void daIoAnnoncer();                                                   // DA: da_iobroker.h
bool daIoRecu(const String& sujet, const String& v);

static void recu(char* sujet, byte* data, unsigned int n) {
  String s(sujet), v((const char*)data, n);
  if (daIoRecu(s, v)) return;                                          // DA: ioBroker-Themen
  if (daFigureRecu(s, v)) return;                                      // DA: Augenstellung, Lidfarbe
  if (daSensorenRecu(s, v)) return;                                    // DA: Bewegungsmelder, Akkumessung
  if (daTonRecu(s, v)) return;                                         // DA: Ton bei Bewegung
  if (s.endsWith("/cligner")) { cligner(); return; }
  if (s.endsWith("/clin")) { clinDoeil(); return; }
  if (s.endsWith("/rollen")) { daAugenRollen(); return; }             // DA: Augenrollen
  if (s.endsWith("/nicken")) { daAugenNicken(); return; }             // DA: Nicken
  if (s.endsWith("/maj/installer")) { majDemander(); return; }
  if (s.endsWith("/prog/set")) { JsonDocument d; d["actif"] = v == "ON"; commandeProg(d.as<JsonVariantConst>()); return; }
  const String a = BASE + "/anim/";
  if (s.startsWith(a) && s.endsWith("/set")) {                         // renne/xxxxxx/anim/<clé>/set
    String cle = s.substring(a.length(), s.length() - 4);
    JsonDocument d;
    d[cle] = v;
    commandeAnim(d.as<JsonVariantConst>()); return;
  }
  JsonDocument d; if (deserializeJson(d, data, n)) return;
  if (s.endsWith("/yeux/set")) commandeYeux(d.as<JsonVariantConst>());
  else if (s.endsWith("/nez/set")) commandeNez(d.as<JsonVariantConst>());
}

static void connecterMQTT() {
  if (!mqtt.connect(("gloweyes-" + ID).c_str(), W.util.c_str(), W.mqmdp.c_str(), (BASE + "/dispo").c_str(), 0, true, "offline")) {
    Serial.printf("MQTT : échec (%d)\n", mqtt.state()); return;
  }
  Serial.println("MQTT connecté");
  mqtt.publish((BASE + "/dispo").c_str(), "online", true);
  annoncerLumiere("Yeux", "yeux", TEINTE_NOM, NB_TEINTES, true, "mdi:eye");
  annoncerLumiere("Nez", "nez", NEZ_EFFETS, NB_NEZ_EFFETS, false, "mdi:circle");
  annoncerBouton("Cligner", "cligner", "mdi:eye-refresh");
  annoncerBouton("Clin d'œil", "clin", "mdi:emoticon-wink");
  annoncerBouton("Augen rollen", "rollen", "mdi:eye-circle-outline");  // DA: Augenrollen
  annoncerBouton("Nicken", "nicken", "mdi:arrow-up-down");             // DA: Nicken
  { JsonDocument d; appareil(d, "Caractère", "caractere");
    d["cmd_t"] = BASE + "/anim/caractere/set"; d["stat_t"] = BASE + "/anim"; d["val_tpl"] = "{{ value_json.caractere_nom }}";
    JsonArray o = d["options"].to<JsonArray>(); for (int i = 0; i < NB_CARACTERES; i++) o.add(CARACTERES[i].nom);
    d["icon"] = "mdi:eye-settings"; annoncer("select", "caractere", d); }
  { JsonDocument d; appareil(d, "Style des yeux", "style_yeux");
    d["cmd_t"] = BASE + "/anim/style/set"; d["stat_t"] = BASE + "/anim"; d["val_tpl"] = "{{ value_json.style_nom }}";
    JsonArray o = d["options"].to<JsonArray>(); for (int i = 0; i < NB_STYLES; i++) o.add(STYLES[i]);
    d["icon"] = "mdi:eye-outline"; annoncer("select", "style_yeux", d); }
  retirer("select", "style"); retirer("number", "vivacite"); retirer("number", "amplitude"); retirer("number", "clignement");
  { JsonDocument d; appareil(d, "Programmation horaire", "prog");
    d["cmd_t"] = BASE + "/prog/set"; d["stat_t"] = BASE + "/prog"; d["icon"] = "mdi:calendar-clock"; annoncer("switch", "prog", d); }
  { JsonDocument d; appareil(d, "Firmware", "maj");
    d["stat_t"] = BASE + "/maj"; d["cmd_t"] = BASE + "/maj/installer"; d["pl_inst"] = "install";
    d["dev_cla"] = "firmware"; d["ent_cat"] = "config"; annoncer("update", "maj", d); }
  // DA: Passage/Batterie meldet daSensorenAnnoncer() an, nur solange in der App eingeschaltet
  for (const char* t : {"/yeux/set", "/nez/set", "/cligner", "/clin", "/rollen", "/nicken", "/anim/+/set", "/prog/set", "/maj/installer"})   // DA: /rollen, /nicken
    mqtt.subscribe((BASE + t).c_str());
  etatYeux(); etatNez(); etatAnim(); etatProg(); etatMaj(); publierBatterie(vbat_mV());
  daFigureAnnoncer();                                                  // DA: Augenstellung, Lidfarbe
  daSensorenAnnoncer();                                                // DA: Bewegungsmelder, Akkumessung
  daTonAnnoncer();                                                     // DA: Ton bei Bewegung
  daIoAnnoncer();                                                      // DA: ioBroker-Themen
}

// ------------------------------------------------------------------ démarrage et boucle
void reseauDemarrer() {
  uint8_t m[6]; WiFi.macAddress(m);
  char b[7]; snprintf(b, sizeof b, "%02x%02x%02x", m[3], m[4], m[5]); ID = b; BASE = "gloweyes/" + ID;
  if (!reseauConfigure()) return;
  WiFi.mode(WIFI_STA); WiFi.setHostname(nomReseau().c_str()); WiFi.begin(W.ssid.c_str(), W.mdp.c_str());
  if (W.batExt) WiFi.setSleep(false);                    // batterie externe : radio toujours active, ≈ 80 mA tirés en continu
  mqtt.setServer(W.hote.c_str(), W.port); mqtt.setCallback(recu); mqtt.setBufferSize(1536); mqtt.setSocketTimeout(2);
  ArduinoOTA.setHostname(nomReseau().c_str());
#ifdef OTA_MDP
  ArduinoOTA.setPassword(OTA_MDP);
#endif
  ArduinoOTA.onStart([] { progressionDebut(); });
  ArduinoOTA.onProgress([](unsigned int p, unsigned int t) { if (t) progression(p * 100ULL / t); });
  ArduinoOTA.onEnd([] { progressionFin(true); });
  ArduinoOTA.onError([](ota_error_t) { progressionFin(false); });
  tPerte = millis();
}

void reseauBoucle() {
  if (!reseauConfigure()) return;
  if (!reseauConnecte()) {
    // Tant que le WiFi maison est introuvable, ses recherches perturbent le point d'accès : on les suspend
    // pendant qu'un téléphone est connecté à GlowEyes, et on retente toutes les 2 min sinon.
    if (!staEnPause && paClients() > 0 && millis() - tPerte > 20000) { WiFi.disconnect(false, false); staEnPause = true; }
    if ((staEnPause || millis() - tPerte > 120000) && paClients() == 0 && millis() - tRelance > 120000) {
      tRelance = millis(); staEnPause = false; tPerte = millis(); WiFi.begin(W.ssid.c_str(), W.mdp.c_str());
    }
    return;
  }
  tPerte = millis(); staEnPause = false;
  if (!otaPret) {
    ArduinoOTA.begin(); otaPret = true; MDNS.addService("http", "tcp", 80);   // appli : http://gloweyes.local
    configTzTime(P.tz, "pool.ntp.org", "time.cloudflare.com");
    Serial.printf("WiFi maison : %s\n", WiFi.localIP().toString().c_str());
  }
  ArduinoOTA.handle();
  if (W.hote.length() && !mqtt.connected() && (tEssai == 0 || millis() - tEssai > 30000)) { tEssai = millis(); connecterMQTT(); }
  mqtt.loop();
}
