// ============================================================================
//  effets.h  -  BIBLIOTHÈQUE DES ANIMATIONS
//
//  Une animation = une fonction qui dit, pour une zone et un instant donnés,
//  à quel niveau elle doit briller : 0.0 (éteinte) … 1.0 (pleine luminosité).
//  Le programme s'occupe du reste : luminosité générale, réglage de chaque zone,
//  zones désactivées, correction gamma, limite de chaleur, fondus.
//
//  AJOUTER UNE ANIMATION (2 étapes) :
//   1. écrire la fonction, sur le modèle :
//
//        float monEffet(uint8_t z, const Ctx& c) {
//          // z      : numéro de la zone (0 = Z1 … 13 = Z14)
//          // c.rang : rang de la zone parmi les zones allumées (0 … c.n-1)
//          // c.n    : nombre de zones allumées
//          // c.t    : millisecondes depuis le lancement de l'animation
//          // c.v    : vitesse (1 = normale ; 2 = deux fois plus vite…)
//          // c.p    : paramètre libre 0..1 (curseur « Réglage » de la page web)
//          return (c.rang == (c.t / 1000) % c.n) ? 1.0f : 0.0f;   // une zone par seconde
//        }
//
//   2. l'ajouter dans la liste EFFETS[] en bas de ce fichier :
//        {"Mon effet", monEffet, "Nom du réglage", false, 0},  // nullptr s'il n'a pas de réglage ;
//                                                   // true = rangé dans « Animations » (+ durée du cycle en ms)
//
//  Plus simple : les animations faites d'allumages et d'extinctions se créent directement
//  dans la page des réglages (« Animations personnalisées »), sans reprogrammer.
//
//  Puis téléverser (par le Wi-Fi) : l'animation apparaît dans la page web.
// ============================================================================
#pragma once
#include <Arduino.h>
#include "config.h"

struct Ctx {
  uint32_t t;      // ms depuis le lancement de l'animation
  float    v;      // vitesse : 1 = normale
  float    p;      // paramètre libre 0..1
  uint8_t  n;      // nombre de zones allumées
  uint8_t  rang;   // rang de cette zone parmi les zones allumées
};
typedef float (*FonctionEffet)(uint8_t z, const Ctx& c);
struct Effet { const char* nom; FonctionEffet f; const char* reglage; bool animation; float cycle; };
// cycle = durée d'un cycle complet en ms (animations) : c'est la durée jouée une fois en mode boucle.
// animation = true : scène complète de l'enseigne (section « Animations » de la page) ;
//             false : effet général appliqué à toutes les zones (section « Effets »)

// ---------------------------------------------------------------- outils
static inline float borne01(float x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }
static inline float phase(const Ctx& c, float periodeMs) { return fmodf(c.t * c.v / periodeMs, 1.0f); }
static inline float hasard(uint32_t a, uint32_t b) {        // nombre pseudo-aléatoire 0..1, stable
  uint32_t h = a * 374761393u + b * 668265263u;
  h = (h ^ (h >> 13)) * 1274126177u;
  return (h ^ (h >> 16)) / 4294967295.0f;
}

// ---------------------------------------------------------------- outils pour les scènes
static inline float lisse(float x) { x = borne01(x); return x * x * (3 - 2 * x); }       // fondu en douceur
static inline float fondu(float t, float debut, float duree) { return lisse((t - debut) / duree); } // 0 → 1
static inline int8_t indexDans(const uint8_t* g, uint8_t n, uint8_t z) { for (uint8_t i = 0; i < n; i++) if (g[i] == z) return i; return -1; }
static inline bool estBrocheDecos(uint8_t z) { return z == Z_BROCHE || z == Z_DECOS; }

// Broche qui tourne : fondus rapides sur Kebab 1 → 4 qui se chevauchent.
// tours = position de rotation (1 = un tour complet). Renvoie -1 si z n'est pas une partie du kebab.
float brocheTourne(uint8_t z, float tours) {
  int8_t k = indexDans(KEBAB, 4, z);
  if (k < 0) return -1;
  float d = fmodf(tours - k / 4.0f + 100.0f, 1.0f);
  if (d > 0.5f) d = 1.0f - d;                         // distance circulaire 0 … 0,5 tour
  return lisse(1.0f - d / 0.375f);                    // chaque partie brille 3/4 de tour : chevauchement
}

// ---------------------------------------------------------------- ANIMATIONS (scènes)
// Durées en millisecondes à vitesse normale ; modifiez-les ici pour ajuster les scènes.

// Chaque animation a un cycle complet (durée en ms à vitesse normale) : c'est ce qui est joué une fois
// dans le mode « Toutes les animations en boucle ». Modifiez ces constantes pour ajuster les scènes.

// Animation 1 : broche qui tourne de plus en plus vite avec le contour de la broche (+ décos),
// puis extinction de la broche, puis allumages rapides : plaques, cadre bleu, contour, DONER + KEBAB ;
// tout reste allumé un moment, puis extinction douce.
const float A1_ACCEL = 8000, A1_TOUR_LENT = 1600, A1_TOUR_RAPIDE = 180;   // 1 tour en 1,6 s → 0,18 s
const float A1_EXT_BROCHE = 800, A1_FONDU = 250, A1_TENUE = 2500, A1_EXTINCTION = 800;
const float A1_CYCLE = A1_ACCEL + A1_EXT_BROCHE + 4 * A1_FONDU + A1_TENUE + A1_EXTINCTION;
float animation1(uint8_t z, const Ctx& c) {
  const float tB = A1_ACCEL, tC = tB + A1_EXT_BROCHE, tD = tC + 4 * A1_FONDU + A1_TENUE;
  float t = fmodf(c.t * c.v, A1_CYCLE);
  float r = A1_TOUR_LENT / A1_TOUR_RAPIDE, lr = logf(r);
  float tours = (t < tB) ? (A1_ACCEL / (A1_TOUR_LENT * lr)) * (powf(r, t / A1_ACCEL) - 1)
                         : (A1_ACCEL / (A1_TOUR_LENT * lr)) * (r - 1) + (t - tB) / A1_TOUR_RAPIDE;
  float sortie = (t < tD) ? 1.0f : 1.0f - fondu(t, tD, A1_EXTINCTION);
  float b = brocheTourne(z, tours);
  if (b >= 0) return (t < tB) ? b : b * (1.0f - fondu(t, tB, A1_EXT_BROCHE));   // la broche s'éteint
  if (estBrocheDecos(z)) return fondu(t, 0, 400) * sortie;                       // contour de la broche + décos
  if (t < tC) return 0.0f;                                                       // rien d'autre au début
  int8_t etape = -1;
  if (z == Z_PLAQUES) etape = 0;
  else if (z == Z_CADRE) etape = 1;
  else if (indexDans(CONTOUR, 3, z) >= 0) etape = 2;
  else if (z == Z_TXT_DONER || z == Z_TXT_KEBAB) etape = 3;
  if (etape < 0) return 0.0f;
  return fondu(t, tC + etape * A1_FONDU, A1_FONDU) * sortie;
}

// Animation 2 : DONER et KEBAB s'allument en alternance + broche qui tourne lentement ; le reste allumé.
const float A2_ALTERNANCE = 3000, A2_FONDU = 500, A2_TOUR = 6000;
const float A2_CYCLE = 4 * A2_ALTERNANCE;                 // DONER, KEBAB, DONER, KEBAB
float animation2(uint8_t z, const Ctx& c) {
  float t = fmodf(c.t * c.v, A2_CYCLE);
  float b = brocheTourne(z, t / A2_TOUR);
  if (b >= 0) return b;
  float p = fmodf(t, 2 * A2_ALTERNANCE);
  float doner = (p < A2_ALTERNANCE) ? fondu(p, 0, A2_FONDU) : 1.0f - fondu(p, A2_ALTERNANCE, A2_FONDU);
  if (z == Z_TXT_DONER) return doner;
  if (z == Z_TXT_KEBAB) return 1.0f - doner;
  return 1.0f;
}

// Animation 3 (= animation d'origine de l'enseigne) : broche du kebab à tour de rôle,
// contour qui scintille (circuits 1, 2, 3 en alternance), tout le reste allumé.
const float A3_PERIODE = 2400;
const float A3_CYCLE = 5 * A3_PERIODE;
float animation3(uint8_t z, const Ctx& c) {
  float ph = fmodf(c.t * c.v / A3_PERIODE, 1.0f);
  int8_t k = indexDans(KEBAB, 4, z);
  if (k >= 0) return ((uint8_t)(ph * 4) == k) ? 1.0f : 0.0f;
  k = indexDans(CONTOUR, 3, z);
  if (k >= 0) return ((uint8_t)(fmodf(ph * 3.0f, 1.0f) * 3) == k) ? 1.0f : 0.0f;
  return 1.0f;
}

// Animation 4 : cadre bleu et plaques chauffantes clignotent en alternance + broche qui tourne ;
// DONER, KEBAB, contour, contour de la broche et décos allumés.
const float A4_DEMI = 750, A4_TOUR = 1500;
const float A4_CYCLE = 16 * A4_DEMI;
float animation4(uint8_t z, const Ctx& c) {
  float t = fmodf(c.t * c.v, A4_CYCLE);
  float b = brocheTourne(z, t / A4_TOUR);
  if (b >= 0) return b;
  bool cadre = fmodf(t, 2 * A4_DEMI) < A4_DEMI;
  if (z == Z_CADRE) return cadre ? 1.0f : 0.0f;
  if (z == Z_PLAQUES) return cadre ? 0.0f : 1.0f;
  return 1.0f;
}

// Enchaînement (mode « Toutes les animations en boucle ») : défini dans perso.h, car il enchaîne
// aussi les animations personnalisées créées dans la page des réglages.
float enchainement(uint8_t z, const Ctx& c);

// ---------------------------------------------------------------- EFFETS (appliqués à toutes les zones)

float fixe(uint8_t z, const Ctx& c) { return 1.0f; }

float chenillard(uint8_t z, const Ctx& c) {
  float tete = phase(c, 3000.0f) * c.n;
  float d = fmodf(tete - c.rang + c.n, (float)c.n);  // distance derrière la tête
  float trainee = 0.3f + c.p * 4;                     // réglage = longueur de la traînée
  return d < 1 ? 1.0f : borne01(1 - (d - 1) / trainee) * 0.7f;
}

float vague(uint8_t z, const Ctx& c) {
  return 0.5f + 0.5f * sinf(2 * PI * (phase(c, 4000.0f) - (float)c.rang / c.n));
}

float scintillement(uint8_t z, const Ctx& c) {
  float pas = 350.0f / c.v;
  uint32_t k = c.t / pas;
  float f = (c.t - k * pas) / pas;
  float a = hasard(z, k), b = hasard(z, k + 1);
  float seuil = 0.8f - c.p * 0.7f;                    // réglage = densité d'étincelles
  float x = a + (b - a) * f;
  return x > seuil ? 1.0f : 0.15f + x * 0.4f;
}

float alternance(uint8_t z, const Ctx& c) {
  return ((c.rang % 2) == 0) == (phase(c, 1200.0f) < 0.5f) ? 1.0f : 0.0f;
}

float remplissage(uint8_t z, const Ctx& c) {
  float pos = phase(c, 4000.0f) * (c.n + 1);
  return (c.rang < pos && pos < c.n + 0.999f) ? 1.0f : 0.0f;
}

// ---------------------------------------------------------------- LISTE DES ANIMATIONS
// L'ordre est celui de la page web. La première est jouée au démarrage (modifiable dans la page des réglages).
const Effet EFFETS[] = {
  {"Toutes les animations en boucle", enchainement, nullptr,        true, 0},    // lancée au démarrage
  {"Animation 1 : broche + allumages", animation1, nullptr,        true, A1_CYCLE},
  {"Animation 2 : DONER / KEBAB", animation2, nullptr,             true, A2_CYCLE},
  {"Animation 3 : d'origine", animation3, nullptr,                 true, A3_CYCLE},
  {"Animation 4 : cadre / plaques", animation4, nullptr,           true, A4_CYCLE},
  {"Fixe",                fixe,               nullptr,               false, 0},
  {"Chenillard",          chenillard,         "Longueur de traînée", false, 0},
  {"Vague",               vague,              nullptr,               false, 0},
  {"Scintillement",       scintillement,      "Densité",             false, 0},
  {"Alternance",          alternance,         nullptr,               false, 0},
  {"Remplissage",         remplissage,        nullptr,               false, 0},
};
const uint8_t NB_EFFETS = sizeof(EFFETS) / sizeof(EFFETS[0]);
