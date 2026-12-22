// Display-Augen: Befehle für Bewegungsmelder und Akkumessung (da_sensoren.h), gleich für App (POST /sensoren)
// und Home Assistant (MQTT). Eingebunden von main.cpp nach reseau.h.
//   JSON  {"pir": bool, "akku": bool}
//   MQTT  switch „Bewegungsmelder“, switch „Akkumessung“ (nur wenn die Platine den Pin vorsieht);
//         binary_sensor „Passage“ und sensor „Batterie“ erscheinen nur, solange die Funktion an ist.
//         Status als JSON auf <BASE>/sensoren
#pragma once

void daEtatSensoren();
void daSensorenAnnoncer();

void daCommandeSensoren(JsonVariantConst d) {
  bool neu = false;
  if (d["pir"].is<bool>() && daPirMoeglich() && d["pir"].as<bool>() != daSens.pir) {
    daSens.pir = d["pir"]; neu = true;
    if (daSens.pir) { daPirPin(); E.dernierPassage = millis(); }       // frisch eingeschaltet: erst nach VEILLE_S einschlafen
    else if (E.endormi) { E.endormi = false; if (yeuxVisibles()) ouvrirYeux(); }   // ohne Melder wacht die Figur auf
  }
  if (d["akku"].is<bool>() && daAkkuMoeglich() && d["akku"].as<bool>() != daSens.akku) { daSens.akku = d["akku"]; neu = true; }
  if (!neu) { daEtatSensoren(); return; }
  daSensorenSauver(prefs);
  if (mqtt.connected()) daSensorenAnnoncer();                          // Passage/Batterie in Home Assistant an- oder abmelden
  daEtatSensoren();
}

void daRemplirSensoren(JsonObject d) {
  d["pir"] = daPirAktiv(); d["akku"] = daAkkuAktiv();
  d["pir_pin"] = PIN_PIR; d["akku_pin"] = PIN_VBAT;                    // -1: auf dieser Platine nicht vorgesehen
}

// ------------------------------------------------------------------ Home Assistant
void daEtatSensoren() { if (!mqtt.connected()) return; JsonDocument d; daRemplirSensoren(d.to<JsonObject>()); publier(BASE + "/sensoren", d); }

void daSensorenAnnoncer() {
  if (daPirMoeglich()) {
    JsonDocument d; appareil(d, "Bewegungsmelder", "pir_an");
    d["cmd_t"] = BASE + "/sensoren/pir/set"; d["stat_t"] = BASE + "/sensoren"; d["val_tpl"] = "{{ 'ON' if value_json.pir else 'OFF' }}";
    d["icon"] = "mdi:motion-sensor"; d["ent_cat"] = "config"; annoncer("switch", "pir_an", d);
  }
  if (daAkkuMoeglich()) {
    JsonDocument d; appareil(d, "Akkumessung", "akku_an");
    d["cmd_t"] = BASE + "/sensoren/akku/set"; d["stat_t"] = BASE + "/sensoren"; d["val_tpl"] = "{{ 'ON' if value_json.akku else 'OFF' }}";
    d["icon"] = "mdi:battery-heart-variant"; d["ent_cat"] = "config"; annoncer("switch", "akku_an", d);
  }
  if (daPirAktiv()) { JsonDocument d; appareil(d, "Passage", "passage"); d["stat_t"] = BASE + "/passage"; d["dev_cla"] = "motion"; annoncer("binary_sensor", "passage", d); }
  else retirer("binary_sensor", "passage");
  if (daAkkuAktiv()) { JsonDocument d; appareil(d, "Batterie", "batterie"); d["stat_t"] = BASE + "/batterie"; d["dev_cla"] = "voltage";
    d["unit_of_meas"] = "V"; d["stat_cla"] = "measurement"; annoncer("sensor", "batterie", d); publierBatterie(vbat_mV()); }
  else retirer("sensor", "batterie");
  mqtt.subscribe((BASE + "/sensoren/+/set").c_str());
  daEtatSensoren();
}

bool daSensorenRecu(const String& sujet, const String& v) {           // true: Nachricht war für die Sensoren
  const String a = BASE + "/sensoren/";
  if (!sujet.startsWith(a) || !sujet.endsWith("/set")) return false;
  const String cle = sujet.substring(a.length(), sujet.length() - 4);
  JsonDocument d;
  if (cle == "pir") d["pir"] = v == "ON";
  else if (cle == "akku") d["akku"] = v == "ON";
  else return true;
  daCommandeSensoren(d.as<JsonVariantConst>());
  return true;
}
