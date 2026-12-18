/*
  AfficheLED.ino  -  Enseigne LED 14 zones (carte JLCPCB "Affiche LED ESP32 v3")
  ===============================================================================
  Carte    : ESP32 DevKit (ESP32-WROOM-32). Arduino IDE 2 + cœur "esp32 by Espressif" 2.x ou 3.x.
  Fichiers : AfficheLED.ino  programme principal (rien à modifier en temps normal)
             effets.h        LES ANIMATIONS : c'est ici qu'on en ajoute ou qu'on les modifie
             perso.h         animations personnalisées (page des réglages) et mode boucle
             config.h        matériel (broches, noms des zones, chaleur)
             secrets.h       Wi-Fi et mot de passe des mises à jour
             page.h          page web

  - Page web : http://affiche-led.local (ou l'adresse IP affichée dans le moniteur série)
  - Au démarrage : les animations s'enchaînent en boucle (modifiable dans la page des réglages)
  - Page des réglages (pondération des zones, mise à jour du programme…) : http://affiche-led.local/reglages
  - Mises à jour par le Wi-Fi : Arduino IDE (port réseau "affiche-led") ou page des réglages
  - Si la box est injoignable : réseau de secours "Affiche-LED" (mot de passe affiche123),
    page à http://192.168.4.1 ; l'ESP32 continue d'essayer de rejoindre la box.
  - Bouton (facultatif, GPIO13) : appui court = marche/arrêt, appui long = animation suivante.
  Aucune bibliothèque à installer : tout est fourni avec le cœur ESP32.
*/

#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <Update.h>
#include <time.h>
#include "config.h"
#include "secrets.h"
#include "effets.h"
#include "perso.h"
#include "page.h"

// ------------------------------------------------------------------ réglages mémorisés
struct Reglages {
  uint32_t version;
  uint8_t  master;          // luminosité générale 0..255 (indépendante des animations)
  uint8_t  zMin[NZ];        // pondération : niveau le plus bas d'une zone allumée (0..255)
  uint8_t  zMax[NZ];        // pondération : niveau maximal de la zone (0..255)
  bool     zoneOn[NZ];
  uint8_t  vitesse;         // 1..100, 50 = vitesse normale
  uint8_t  param;           // réglage de l'animation 0..255
  uint8_t  demarrage;       // animation lancée à la mise sous tension
  uint8_t  limiteW;         // limite de chaleur (W), 0 = aucune
  bool     prog;            // programmation horaire
  uint16_t onMin, offMin;   // minutes depuis minuit
  char     nom[NZ][17];
};
const uint32_t REGLAGES_VERSION = 0xAF1E0540;   // v5 : pondération min/max par zone, enchaînement au démarrage

Reglages R;
Preferences prefs;
WebServer server(80);

bool     power = true;      // allumée à chaque démarrage
uint8_t  effet = 0;         // animation en cours
uint32_t t0Effet = 0;       // instant de lancement de l'animation
float    niveau[NZ];        // niveau affiché 0..1 (après lissage)
float    reduc = 1.0f;      // réduction appliquée par la limite de chaleur
float    chaleurW = 0;
int8_t   solo = -1;         // zone en test (page réglages), -1 = aucune
uint32_t tSolo = 0;
bool     aSauver = false;
uint32_t tModif = 0;
bool     servicesOk = false, apActif = false;
uint32_t tPerteWifi = 0;

// ------------------------------------------------------------------ PWM (cœur 2.x et 3.x)
void pwmInit() {
  for (uint8_t i = 0; i < NZ; i++) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
    ledcAttach(ZONE_PINS[i], PWM_FREQ, PWM_BITS);
#else
    ledcSetup(i, PWM_FREQ, PWM_BITS);
    ledcAttachPin(ZONE_PINS[i], i);
#endif
  }
}
void pwmEcrire(uint8_t i, uint32_t duty) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(ZONE_PINS[i], duty);
#else
  ledcWrite(i, duty);
#endif
}
void toutEteindre() { for (uint8_t i = 0; i < NZ; i++) pwmEcrire(i, 0); }

// ------------------------------------------------------------------ mémoire
void reglagesParDefaut() {
  memset(&R, 0, sizeof(R));
  R.version = REGLAGES_VERSION;
  R.master = 102;           // luminosité générale par défaut : 40 %
  R.vitesse = 50;
  R.param = 128;
  R.demarrage = 0;
  R.limiteW = LIMITE_DEFAUT_W;
  R.onMin = 18 * 60;
  R.offMin = 23 * 60 + 30;
  for (uint8_t i = 0; i < NZ; i++) {
    R.zMin[i] = 0;
    R.zMax[i] = (MAX_DEFAUT_PCT[i] * 255 + 50) / 100;
    R.zoneOn[i] = true;
    strlcpy(R.nom[i], NOMS_DEFAUT[i], sizeof(R.nom[i]));
  }
}
void chargerReglages() {
  prefs.begin("affiche", true);
  size_t n = prefs.getBytes("r", &R, sizeof(R));
  prefs.end();
  if (n != sizeof(R) || R.version != REGLAGES_VERSION) reglagesParDefaut();
  chargerPerso();
  if (!effetValide(R.demarrage)) R.demarrage = 0;
  R.vitesse = constrain(R.vitesse, 1, 100);
  if (R.limiteW > 20) R.limiteW = 20;
}
void sauverReglages() {
  prefs.begin("affiche", false);
  prefs.putBytes("r", &R, sizeof(R));
  prefs.end();
}
void modifie() { aSauver = true; tModif = millis(); }     // écriture différée (ménage la flash)

void lancerEffet(uint8_t e) { effet = effetValide(e) ? e : 0; t0Effet = millis(); }
uint8_t effetSuivant(uint8_t e) {
  for (uint8_t i = 1; i <= NB_EFFETS + NB_PERSO; i++) {
    uint8_t s = (e + i) % (NB_EFFETS + NB_PERSO);
    if (effetValide(s)) return s;
  }
  return 0;
}

// ------------------------------------------------------------------ moteur d'animation
void majSorties() {
  static uint32_t tPrec = 0;
  uint32_t ms = millis();
  if (ms - tPrec < 10) return;                          // 100 images / s
  tPrec = ms;

  Ctx c;
  c.t = ms - t0Effet;
  c.v = powf(2.0f, (R.vitesse - 50) / 25.0f);           // ×0,25 … ×1 … ×4
  c.p = R.param / 255.0f;
  c.n = 0;
  for (uint8_t i = 0; i < NZ; i++) if (R.zoneOn[i] && ZONE_UTILISEE[i]) c.n++;
  if (c.n == 0) c.n = 1;

  bool soloActif = solo >= 0 && ms - tSolo < 20000;
  if (solo >= 0 && !soloActif) solo = -1;
  float rapport[NZ], brut = 0;
  uint8_t rang = 0;
  for (uint8_t i = 0; i < NZ; i++) {
    float cible = 0;
    if (R.zoneOn[i] && ZONE_UTILISEE[i]) {
      c.rang = rang++;
      float e = borne01(evalEffet(effet, i, c));                         // 1. animation
      if (soloActif) e = (i == solo) ? 1.0f : 0.0f;                     //    (ou test d'une zone seule)
      float w = (e < 0.0005f) ? 0.0f                                    // 2. pondération de la zone
              : (R.zMin[i] + (R.zMax[i] - R.zMin[i]) * e) / 255.0f;
      if (power || soloActif) cible = w * (R.master / 255.0f);          // 3. luminosité générale
    }
    niveau[i] += (cible - niveau[i]) * 0.35f;           // léger lissage (≈ 25 ms)
    if (fabsf(cible - niveau[i]) < 0.0005f) niveau[i] = cible;
    rapport[i] = powf(niveau[i], 2.2f);                 // correction gamma : variation perçue linéaire
    brut += rapport[i] * CHALEUR_W[i];
  }
  // limite de chaleur : toutes les zones baissent ensemble si nécessaire (baisse rapide, remontée lente)
  float voulu = (R.limiteW && brut > R.limiteW) ? R.limiteW / brut : 1.0f;
  reduc += (voulu - reduc) * (voulu < reduc ? 0.3f : 0.01f);
  chaleurW = brut * reduc;
  for (uint8_t i = 0; i < NZ; i++) pwmEcrire(i, (uint32_t)(rapport[i] * reduc * PWM_MAX + 0.5f));
}

// ------------------------------------------------------------------ bouton
void gererBouton() {
  static bool etatPrec = HIGH, longFait = false;
  static uint32_t tAppui = 0, tChange = 0;
  bool e = digitalRead(BTN_PIN);
  uint32_t ms = millis();
  if (e != etatPrec && ms - tChange > 30) {
    tChange = ms; etatPrec = e;
    if (e == LOW) { tAppui = ms; longFait = false; }
    else if (!longFait) power = !power;
  }
  if (etatPrec == LOW && !longFait && ms - tAppui > 800) { longFait = true; power = true; lancerEffet(effetSuivant(effet)); }
}

// ------------------------------------------------------------------ programmation horaire
void gererProgrammation() {
  static uint32_t tPrec = 0;
  static int8_t dansPrec = -1;
  if (!R.prog || millis() - tPrec < 5000) return;
  tPrec = millis();
  struct tm t;
  if (!getLocalTime(&t, 10)) return;
  uint16_t m = t.tm_hour * 60 + t.tm_min;
  bool dans = (R.onMin <= R.offMin) ? (m >= R.onMin && m < R.offMin) : (m >= R.onMin || m < R.offMin);
  if (dansPrec != -1 && (int8_t)dans != dansPrec) power = dans;
  dansPrec = dans;
}

// ------------------------------------------------------------------ API web
String jsonTexte(const char* s) {
  String o = "\"";
  for (; *s; s++) { if (*s == '"' || *s == '\\') o += '\\'; if ((uint8_t)*s >= 0x20) o += *s; }
  return o + "\"";
}

String etatJson() {
  String j;
  j.reserve(1400);
  j = "{\"power\":" + String(power ? 1 : 0) + ",\"master\":" + R.master + ",\"effet\":" + effet +
      ",\"vitesse\":" + R.vitesse + ",\"param\":" + R.param + ",\"demarrage\":" + R.demarrage +
      ",\"lim\":" + R.limiteW + ",\"ch\":" + String(chaleurW, 1) + ",\"red\":" + (int)(reduc * 100 + 0.5f) +
      ",\"prog\":" + String(R.prog ? 1 : 0) + ",\"on\":" + R.onMin + ",\"off\":" + R.offMin;
  struct tm t;
  char h[8] = "";
  if (getLocalTime(&t, 0)) strftime(h, sizeof(h), "%H:%M", &t);
  j += ",\"heure\":\"" + String(h) + "\",\"ver\":\"" VERSION_PROGRAMME "\",\"ip\":\"" +
       (WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : WiFi.softAPIP().toString()) +
       "\",\"rssi\":" + WiFi.RSSI() + ",\"zones\":[";
  for (uint8_t i = 0; i < NZ; i++) {
    if (i) j += ',';
    j += "{\"n\":" + jsonTexte(R.nom[i]) + ",\"o\":" + (R.zoneOn[i] ? 1 : 0) +
         ",\"l\":" + (int)(niveau[i] * 100 + 0.5f) + ",\"u\":" + (ZONE_UTILISEE[i] ? 1 : 0) +
         ",\"mn\":" + R.zMin[i] + ",\"mx\":" + R.zMax[i] + "}";
  }
  return j + "]}";
}

uint16_t lireHeure(const String& v) {            // "HH:MM" -> minutes
  int p = v.indexOf(':');
  if (p < 0) return 0;
  return constrain(v.substring(0, p).toInt(), 0, 23) * 60 + constrain(v.substring(p + 1).toInt(), 0, 59);
}

void apiSet() {
  for (uint8_t a = 0; a < server.args(); a++) {
    String k = server.argName(a), v = server.arg(a);
    int n = v.toInt();
    if (k == "power")          power = n;
    else if (k == "master")    { R.master = constrain(n, 0, 255); modifie(); }
    else if (k == "effet")     { lancerEffet(n); power = true; }
    else if (k == "vitesse")   { R.vitesse = constrain(n, 1, 100); modifie(); }
    else if (k == "param")     { R.param = constrain(n, 0, 255); modifie(); }
    else if (k == "demarrage") { if (effetValide(n)) { R.demarrage = n; modifie(); } }
    else if (k == "lim")       { R.limiteW = constrain(n, 0, 20); modifie(); }
    else if (k == "prog")      { R.prog = n; modifie(); }
    else if (k == "on")        { R.onMin = lireHeure(v); modifie(); }
    else if (k == "off")       { R.offMin = lireHeure(v); modifie(); }
    else if (k == "solo")      { solo = (n >= 0 && n < NZ) ? n : -1; tSolo = millis(); }
    else if (k.length() >= 2 && k[0] == 'n') {                          // n3=Nom  (zone 4)
      int z = k.substring(1).toInt();
      if (z >= 0 && z < NZ) { strlcpy(R.nom[z], v.c_str(), sizeof(R.nom[z])); modifie(); }
    } else if (k.length() >= 3 && k[0] == 'z') {                        // z3o=1 / z3b=200
      int z = k.substring(1, k.length() - 1).toInt();
      char c = k[k.length() - 1];
      if (z >= 0 && z < NZ) {
        if (c == 'o') R.zoneOn[z] = n;
        if (c == 'n') R.zMin[z] = constrain(n, 0, 255);                 // z3n = minimum
        if (c == 'x') R.zMax[z] = constrain(n, 0, 255);                 // z3x = maximum
        if (R.zMin[z] > R.zMax[z]) R.zMin[z] = R.zMax[z];
        modifie();
      }
    }
  }
  server.send(200, "application/json", etatJson());
}

void apiEffets() {         // liste : id, nom, réglage, animation, cycle (ms), durée en boucle, perso
  String j = "[";
  for (uint8_t e = 0; e < NB_EFFETS + NB_PERSO; e++) {
    if (!effetValide(e)) continue;
    bool perso = e >= NB_EFFETS;
    if (j.length() > 1) j += ',';
    j += "{\"id\":" + String(e) + ",\"n\":" + jsonTexte(nomEffet(e)) +
         ",\"r\":" + jsonTexte(!perso && EFFETS[e].reglage ? EFFETS[e].reglage : "") +
         ",\"a\":" + ((perso || EFFETS[e].animation) ? 1 : 0) + ",\"c\":" + String((uint32_t)cycleEffet(e)) +
         ",\"b\":" + String(boucleEffet(e)) + ",\"p\":" + (perso ? 1 : 0) + ",\"s\":" + String(perso ? e - NB_EFFETS : -1) + "}";
  }
  server.send(200, "application/json", j + "]");
}

// ------------------------------------------------------------------ animations personnalisées
bool autorise() {
  if (server.authenticate("admin", OTA_PASS)) return true;
  server.requestAuthentication();
  return false;
}
uint32_t lireBoucle(const String& v) {             // "0" = exclue, "1" = un cycle, sinon ms
  long b = v.toInt();
  return b <= 0 ? BOUCLE_EXCLUE : (b == 1 ? BOUCLE_UN_CYCLE : (uint32_t)constrain(b, 500, 3600000L));
}
void apiPersoLire() {                              // GET /api/perso?s=2
  int k = server.arg("s").toInt();
  if (k < 0 || k >= NB_PERSO || !P[k].nb) return server.send(404, "text/plain", "absent");
  const AnimPerso& p = P[k];
  String j = "{\"s\":" + String(k) + ",\"id\":" + String(NB_EFFETS + k) + ",\"n\":" + jsonTexte(p.nom) +
             ",\"c\":" + String(p.cycle) + ",\"b\":" + String(p.boucle) + ",\"a\":[";
  for (uint8_t i = 0; i < p.nb; i++) {
    if (i) j += ',';
    j += "[" + String(p.a[i].zones) + "," + p.a[i].niveau + "," + p.a[i].fondu + "," + p.a[i].attente + "]";
  }
  server.send(200, "application/json", j + "]}");
}
void apiPersoEcrire() {                            // POST : s (-1 = nouvelle), n, c, b, a="zones,niv,fondu,att;…" ou del=1
  if (!autorise()) return;
  int k = server.hasArg("s") ? server.arg("s").toInt() : -1;
  if (k >= NB_PERSO) return server.send(400, "text/plain", "emplacement invalide");
  if (server.hasArg("del")) {
    if (k < 0) return server.send(400, "text/plain", "emplacement invalide");
    persoVide(P[k]);
    sauverPerso(k);
    if (effet == NB_EFFETS + k) lancerEffet(0);
    if (R.demarrage == NB_EFFETS + k) { R.demarrage = 0; modifie(); }
    return server.send(200, "application/json", "{\"ok\":1}");
  }
  if (k < 0) for (uint8_t i = 0; i < NB_PERSO && k < 0; i++) if (!P[i].nb) k = i;
  if (k < 0) return server.send(400, "text/plain", "Plus de place : supprimez une animation personnalisée");
  AnimPerso p;
  persoVide(p);
  String a = server.arg("a");
  int pos = 0;
  while (pos < (int)a.length() && p.nb < NB_ACTIONS) {
    int fin = a.indexOf(';', pos);
    if (fin < 0) fin = a.length();
    long v[4] = {0, 0, 0, 0};
    int q = pos;
    for (uint8_t c = 0; c < 4 && q <= fin; c++) {
      int virgule = a.indexOf(',', q);
      if (virgule < 0 || virgule > fin) virgule = fin;
      v[c] = a.substring(q, virgule).toInt();
      q = virgule + 1;
    }
    Action& x = p.a[p.nb];
    x.zones = (uint16_t)(v[0] & 0x3FFF);
    x.niveau = constrain(v[1], 0, 100);
    x.fondu = constrain(v[2], 0, 65000);
    x.attente = constrain(v[3], 0, 65000);
    if (x.zones) p.nb++;
    pos = fin + 1;
  }
  if (!p.nb) return server.send(400, "text/plain", "Ajoutez au moins une action avec une zone");
  String nom = server.arg("n");
  nom.trim();
  if (!nom.length()) nom = "Animation perso " + String(k + 1);
  strlcpy(p.nom, nom.c_str(), sizeof(p.nom));
  p.cycle = constrain(server.arg("c").toInt(), 0L, 3600000L);
  p.boucle = server.hasArg("b") ? lireBoucle(server.arg("b")) : BOUCLE_UN_CYCLE;
  P[k] = p;
  sauverPerso(k);
  if (server.hasArg("lancer") || effet == NB_EFFETS + k) { lancerEffet(NB_EFFETS + k); power = true; }
  server.send(200, "application/json", "{\"ok\":1,\"s\":" + String(k) + ",\"id\":" + String(NB_EFFETS + k) + "}");
}
void apiBoucle() {                                 // POST /api/boucle?id=2&b=12000 (animations intégrées)
  if (!autorise()) return;
  int e = server.arg("id").toInt();
  if (e <= 0 || e >= NB_EFFETS || !EFFETS[e].animation) return server.send(400, "text/plain", "animation invalide");
  boucleStd[e] = lireBoucle(server.arg("b"));
  sauverPerso(-1);
  server.send(200, "application/json", "{\"ok\":1}");
}

// page des réglages (protégée par mot de passe : utilisateur admin + OTA_PASS)
void pageReglages() {
  if (!server.authenticate("admin", OTA_PASS)) return server.requestAuthentication();
  server.send_P(200, "text/html", PAGE_REGLAGES);
}
void finUpdate() {
  if (!server.authenticate("admin", OTA_PASS)) return server.requestAuthentication();
  bool ok = !Update.hasError();
  server.send(ok ? 200 : 500, "text/plain", ok ? "OK" : Update.errorString());
  if (ok) { delay(500); ESP.restart(); }
}
void recevoirUpdate() {
  if (!server.authenticate("admin", OTA_PASS)) return;
  HTTPUpload& u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    toutEteindre();
    Serial.printf("Mise à jour : %s\n", u.filename.c_str());
    Update.begin(UPDATE_SIZE_UNKNOWN);
  } else if (u.status == UPLOAD_FILE_WRITE) {
    Update.write(u.buf, u.currentSize);
  } else if (u.status == UPLOAD_FILE_END) {
    Update.end(true);
    Serial.printf("Mise à jour reçue : %u octets\n", u.totalSize);
  }
}

void demarrerServeur() {
  server.on("/", []() { server.send_P(200, "text/html", PAGE_INDEX); });
  server.on("/api/etat", []() { server.send(200, "application/json", etatJson()); });
  server.on("/api/effets", apiEffets);
  server.on("/api/set", apiSet);
  server.on("/api/perso", HTTP_GET, apiPersoLire);
  server.on("/api/perso", HTTP_POST, apiPersoEcrire);
  server.on("/api/boucle", HTTP_POST, apiBoucle);
  server.on("/reglages", pageReglages);
  server.on("/style.css", []() { server.sendHeader("Cache-Control", "max-age=3600"); server.send_P(200, "text/css", CSS_COMMUN); });
  server.on("/update", HTTP_GET, pageReglages);
  server.on("/update", HTTP_POST, finUpdate, recevoirUpdate);
  server.on("/restart", []() { server.send(200, "text/plain", "OK"); delay(300); ESP.restart(); });
  server.onNotFound([]() { server.sendHeader("Location", "/"); server.send(302); });
  server.begin();
}

// ------------------------------------------------------------------ Wi-Fi
void demarrerServicesReseau() {          // une fois connecté à la box
  MDNS.begin(HOSTNAME);
  MDNS.addService("http", "tcp", 80);
  ArduinoOTA.setHostname(HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASS);
  ArduinoOTA.onStart([]() { toutEteindre(); });
  ArduinoOTA.begin();
  configTzTime(TZ_PARIS, "pool.ntp.org", "time.google.com");
  servicesOk = true;
  Serial.printf("Connecté à %s : http://%s  ou  http://%s.local\n", WIFI_SSID, WiFi.localIP().toString().c_str(), HOSTNAME);
}

void gererWifi() {
  uint32_t ms = millis();
  if (WiFi.status() == WL_CONNECTED) {
    if (!servicesOk) demarrerServicesReseau();
    tPerteWifi = 0;
    if (apActif && ms > 120000) {        // la box est revenue : on coupe le réseau de secours
      WiFi.softAPdisconnect(true);
      WiFi.mode(WIFI_STA);
      apActif = false;
    }
  } else {
    if (!tPerteWifi) tPerteWifi = ms;
    if (!apActif && ms - tPerteWifi > 20000) {   // box injoignable depuis 20 s : réseau de secours
      WiFi.mode(WIFI_AP_STA);
      WiFi.softAP(AP_SSID, AP_PASS);
      apActif = true;
      Serial.printf("Box injoignable : réseau de secours %s -> http://192.168.4.1\n", AP_SSID);
    }
  }
}

// ------------------------------------------------------------------ setup / loop
void setup() {
  Serial.begin(115200);
  pwmInit();
  toutEteindre();
  pinMode(BTN_PIN, INPUT_PULLUP);
  chargerReglages();
  lancerEffet(R.demarrage);
  Serial.printf("\nAffiche LED v%s - animation de démarrage : %s\n", VERSION_PROGRAMME, nomEffet(effet));

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
#if IP_FIXE
  WiFi.config(IPAddress(IP_ADRESSE), IPAddress(IP_PASSERELLE), IPAddress(IP_MASQUE), IPAddress(IP_PASSERELLE));
#endif
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  demarrerServeur();
}

void loop() {
  majSorties();
  gererWifi();
  server.handleClient();
  if (servicesOk) ArduinoOTA.handle();
  gererBouton();
  gererProgrammation();
  if (aSauver && millis() - tModif > 3000) { sauverReglages(); aSauver = false; }
}
