// Display-Augen: Befehle für das Figurenprofil (da_figure.h), gleich für App (POST /figure) und Home Assistant (MQTT).
// Eingebunden von main.cpp nach reseau.h. Hooks: web.h (/figure, /etat), reseau.h (Entitäten, Empfang).
//   JSON  {"face": true|false, "stellung": "seitlich"|"vorne", "paup": {"r":..,"g":..,"b":..} | "#rrggbb", "brauen": bool}
//   MQTT  select „Augenstellung“ (seitlich / vorne), text „Lidfarbe“ (#rrggbb), switch „Augenbrauen“; Status als JSON auf <BASE>/figure
#pragma once

static const char* const DA_STELLUNG[2] = {"seitlich", "vorne"};

static bool daHex(const char* s, uint8_t* c) {                         // "#rrggbb" → c[3]
  if (!s || *s != '#' || strlen(s) != 7) return false;
  for (int i = 0; i < 6; i++) if (!isxdigit((unsigned char)s[1 + i])) return false;
  const long v = strtol(s + 1, nullptr, 16);
  c[0] = v >> 16; c[1] = v >> 8; c[2] = v; return true;
}

void daEtatFigure();

void daCommandeFigure(JsonVariantConst d) {
  bool face = daFig.face;
  if (d["face"].is<bool>()) face = d["face"];
  else if (d["stellung"].is<const char*>()) face = !strcmp(d["stellung"], DA_STELLUNG[1]);
  uint8_t c[3]; bool coul = false;
  if (d["paup"].is<JsonObjectConst>()) { c[0] = d["paup"]["r"] | 0; c[1] = d["paup"]["g"] | 0; c[2] = d["paup"]["b"] | 0; coul = true; }
  else if (d["paup"].is<const char*>()) coul = daHex(d["paup"], c);
  if (coul) daFigureCouleur(c[0], c[1], c[2]);
  if (d["brauen"].is<bool>()) daFig.brauen = d["brauen"];
  if (face != daFig.face) { daFig.face = face; communFin(); }          // Spiegelung des rechten Auges neu einstellen
  preparerStyle2();                                                    // Lidtabellen mit der neuen Farbe
  R2.prochain = 0;                                                     // gleich ein neuer Blick
  daFigureSauver(prefs); daEtatFigure();
}

void daRemplirFigure(JsonObject d) {
  char h[8]; snprintf(h, sizeof h, "#%02x%02x%02x", daFig.paup[0], daFig.paup[1], daFig.paup[2]);
  d["face"] = daFig.face; d["stellung"] = DA_STELLUNG[daFig.face]; d["paup"] = h; d["brauen"] = daFig.brauen;
}

// ------------------------------------------------------------------ Home Assistant
void daEtatFigure() { if (!mqtt.connected()) return; JsonDocument d; daRemplirFigure(d.to<JsonObject>()); publier(BASE + "/figure", d); }

void daFigureAnnoncer() {
  { JsonDocument d; appareil(d, "Augenstellung", "stellung");
    d["cmd_t"] = BASE + "/figure/stellung/set"; d["stat_t"] = BASE + "/figure"; d["val_tpl"] = "{{ value_json.stellung }}";
    JsonArray o = d["options"].to<JsonArray>(); o.add(DA_STELLUNG[0]); o.add(DA_STELLUNG[1]);
    d["icon"] = "mdi:eye-arrow-left-outline"; d["ent_cat"] = "config"; annoncer("select", "stellung", d); }
  { JsonDocument d; appareil(d, "Lidfarbe", "lidfarbe");
    d["cmd_t"] = BASE + "/figure/paup/set"; d["stat_t"] = BASE + "/figure"; d["val_tpl"] = "{{ value_json.paup }}";
    d["pattern"] = "^#[0-9a-fA-F]{6}$"; d["min"] = 7; d["max"] = 7;
    d["icon"] = "mdi:palette"; d["ent_cat"] = "config"; annoncer("text", "lidfarbe", d); }
  { JsonDocument d; appareil(d, "Augenbrauen", "brauen");
    d["cmd_t"] = BASE + "/figure/brauen/set"; d["stat_t"] = BASE + "/figure"; d["val_tpl"] = "{{ 'ON' if value_json.brauen else 'OFF' }}";
    d["icon"] = "mdi:emoticon-outline"; d["ent_cat"] = "config"; annoncer("switch", "brauen", d); }
  mqtt.subscribe((BASE + "/figure/+/set").c_str());
  daEtatFigure();
}

bool daFigureRecu(const String& sujet, const String& v) {             // true: Nachricht war für das Figurenprofil
  const String a = BASE + "/figure/";
  if (!sujet.startsWith(a) || !sujet.endsWith("/set")) return false;
  const String cle = sujet.substring(a.length(), sujet.length() - 4);
  JsonDocument d;
  if (cle == "stellung") d["stellung"] = v;
  else if (cle == "paup") d["paup"] = v;
  else if (cle == "brauen") d["brauen"] = v == "ON";
  else return true;
  daCommandeFigure(d.as<JsonVariantConst>());
  return true;
}
