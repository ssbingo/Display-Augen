// Display-Augen: Befehle für den Ton bei Bewegung (da_ton.h), gleich für App (POST /ton) und Home Assistant (MQTT).
// Eingebunden von main.cpp nach da_ton.h.
//   JSON  {"an": bool, "modus": 0–2, "titel": 1–255, "vol": 0–30, "pause": 0–600, "anzahl": 1–255,
//          "geste": 0–3 oder Name, "test": true}
//         modus: 0 zufällig, 1 nächster, 2 fest; geste: 0 keine, 1 zwinkern, 2 Augen rollen, 3 zufällig, 4 nicken
//         ("zwinkern": bool aus da.9 wird noch verstanden); test spielt sofort einen Ton (Prüfung von Lautstärke und SD-Karte)
//   MQTT  switch „Ton bei Bewegung“, select „Geste beim Ton“, select „Ton-Modus“, number „Ton-Lautstärke“, „Ton-Pause“, „Fester Titel“,
//         „Anzahl Titel“, button „Ton abspielen“ – nur wenn die Platine einen DFPlayer vorsieht. Status auf <BASE>/ton
#pragma once

void daEtatTon();

void daCommandeTon(JsonVariantConst d) {
  if (!daTonMoeglich()) return;
  const DaTon vorher = daTon;
  if (d["an"].is<bool>()) daTon.an = d["an"];
  if (d["zwinkern"].is<bool>()) daTon.geste = d["zwinkern"] ? DA_GESTE_ZWINKERN : DA_GESTE_KEINE;   // ältere App
  if (d["geste"].is<int>()) daTon.geste = constrain(d["geste"].as<int>(), 0, DA_GESTEN - 1);
  else if (d["geste"].is<const char*>())
    for (uint8_t i = 0; i < DA_GESTEN; i++) if (!strcmp(d["geste"], DA_TON_GESTE[i])) daTon.geste = i;
  if (d["modus"].is<int>()) daTon.modus = constrain(d["modus"].as<int>(), 0, DA_TON_MODI - 1);
  else if (d["modus"].is<const char*>())
    for (uint8_t i = 0; i < DA_TON_MODI; i++) if (!strcmp(d["modus"], DA_TON_MODUS[i])) daTon.modus = i;
  if (d["titel"].is<int>()) daTon.titel = constrain(d["titel"].as<int>(), 1, 255);
  if (d["vol"].is<int>()) daTon.vol = constrain(d["vol"].as<int>(), 0, 30);
  if (d["pause"].is<int>()) daTon.pause = constrain(d["pause"].as<int>(), 0, 600);
  if (d["anzahl"].is<int>()) daTon.anzahl = constrain(d["anzahl"].as<int>(), 1, 255);
  daTonBegrenzen();
  if (vorher.an != daTon.an || vorher.modus != daTon.modus || vorher.titel != daTon.titel || vorher.vol != daTon.vol ||
      vorher.pause != daTon.pause || vorher.anzahl != daTon.anzahl ||
      vorher.geste != daTon.geste) daTonSauver(prefs);
  if (d["test"] | false) daTonAusloesen(true);
  daEtatTon();
}

void daRemplirTon(JsonObject d) {
  d["an"] = daTon.an; d["modus"] = daTon.modus; d["modus_n"] = DA_TON_MODUS[daTon.modus];
  d["titel"] = daTon.titel; d["vol"] = daTon.vol; d["pause"] = daTon.pause; d["anzahl"] = daTon.anzahl;
  d["geste"] = daTon.geste; d["geste_n"] = DA_TON_GESTE[daTon.geste];
  d["pin"] = PIN_TON;                                                  // -1: Platine ohne DFPlayer, die App blendet die Karte aus
}

// ------------------------------------------------------------------ Home Assistant
void daEtatTon() { if (!mqtt.connected() || !daTonMoeglich()) return; JsonDocument d; daRemplirTon(d.to<JsonObject>()); publier(BASE + "/ton", d); }

static void daTonZahl(const char* nom, const char* cle, const char* feld, int mn, int mx, const char* einheit, const char* icone) {
  JsonDocument d; appareil(d, nom, cle);
  d["cmd_t"] = BASE + "/ton/" + feld + "/set"; d["stat_t"] = BASE + "/ton"; d["val_tpl"] = String("{{ value_json.") + feld + " }}";
  d["min"] = mn; d["max"] = mx; d["mode"] = "box"; if (*einheit) d["unit_of_meas"] = einheit;
  d["icon"] = icone; d["ent_cat"] = "config"; annoncer("number", cle, d);
}

void daTonAnnoncer() {
  if (!daTonMoeglich()) return;
  { JsonDocument d; appareil(d, "Ton bei Bewegung", "ton_an");
    d["cmd_t"] = BASE + "/ton/an/set"; d["stat_t"] = BASE + "/ton"; d["val_tpl"] = "{{ 'ON' if value_json.an else 'OFF' }}";
    d["icon"] = "mdi:music-note"; d["ent_cat"] = "config"; annoncer("switch", "ton_an", d); }
  retirer("switch", "ton_zw");                                         // ersetzt durch „Geste beim Ton“
  { JsonDocument d; appareil(d, "Geste beim Ton", "ton_geste");
    d["cmd_t"] = BASE + "/ton/geste/set"; d["stat_t"] = BASE + "/ton"; d["val_tpl"] = "{{ value_json.geste_n }}";
    JsonArray o = d["options"].to<JsonArray>(); for (auto i : DA_GESTE_REIHE) o.add(DA_TON_GESTE[i]);
    d["icon"] = "mdi:emoticon-wink-outline"; d["ent_cat"] = "config"; annoncer("select", "ton_geste", d); }
  { JsonDocument d; appareil(d, "Ton-Modus", "ton_modus");
    d["cmd_t"] = BASE + "/ton/modus/set"; d["stat_t"] = BASE + "/ton"; d["val_tpl"] = "{{ value_json.modus_n }}";
    JsonArray o = d["options"].to<JsonArray>(); for (auto m : DA_TON_MODUS) o.add(m);
    d["icon"] = "mdi:shuffle-variant"; d["ent_cat"] = "config"; annoncer("select", "ton_modus", d); }
  daTonZahl("Ton-Lautstärke", "ton_vol", "vol", 0, 30, "", "mdi:volume-high");
  daTonZahl("Ton-Pause", "ton_pause", "pause", 0, 600, "s", "mdi:timer-sand");
  daTonZahl("Fester Titel", "ton_titel", "titel", 1, 255, "", "mdi:numeric");
  daTonZahl("Anzahl Titel", "ton_anzahl", "anzahl", 1, 255, "", "mdi:playlist-music");
  { JsonDocument d; appareil(d, "Ton abspielen", "ton_test"); d["cmd_t"] = BASE + "/ton/test/set"; d["icon"] = "mdi:play";
    annoncer("button", "ton_test", d); }
  mqtt.subscribe((BASE + "/ton/+/set").c_str());
  daEtatTon();
}

bool daTonRecu(const String& sujet, const String& v) {                // true: Nachricht war für den Ton
  const String a = BASE + "/ton/";
  if (!sujet.startsWith(a) || !sujet.endsWith("/set")) return false;
  const String cle = sujet.substring(a.length(), sujet.length() - 4);
  JsonDocument d;
  if (cle == "an") d["an"] = v == "ON";
  else if (cle == "geste") d["geste"] = v;
  else if (cle == "modus") d["modus"] = v;
  else if (cle == "vol" || cle == "pause" || cle == "titel" || cle == "anzahl") d[cle] = int(v.toFloat());
  else if (cle == "test") d["test"] = true;
  else return true;
  daCommandeTon(d.as<JsonVariantConst>());
  return true;
}
