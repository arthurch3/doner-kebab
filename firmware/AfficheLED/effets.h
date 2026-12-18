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
//        {"Mon effet", monEffet, "Nom du réglage", false},  // nullptr s'il n'a pas de réglage ;
//                                                            // true = rangé dans « Animations »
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
struct Effet { const char* nom; FonctionEffet f; const char* reglage; bool animation; };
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

// Animation 1 : contour allumé + broche qui tourne de plus en plus vite,
// puis fondus rapides successifs : plaques, cadre, DONER, KEBAB, contour ; tout allumé ; extinction ; on recommence.
const float A1_ACCEL = 8000, A1_TOUR_LENT = 1600, A1_TOUR_RAPIDE = 180;   // accélération : 1 tour en 1,6 s → 0,18 s
const float A1_FONDU = 450, A1_TENUE = 2500, A1_EXTINCTION = 800;
float animation1(uint8_t z, const Ctx& c) {
  const float tB = A1_ACCEL, tC = tB + 5 * A1_FONDU, tD = tC + A1_TENUE, total = tD + A1_EXTINCTION;
  float t = fmodf(c.t * c.v, total);
  // position de la broche : période qui diminue de façon exponentielle, puis vitesse maximale
  float r = A1_TOUR_LENT / A1_TOUR_RAPIDE, lr = logf(r);
  float tours = (t < tB) ? (A1_ACCEL / (A1_TOUR_LENT * lr)) * (powf(r, t / A1_ACCEL) - 1)
                         : (A1_ACCEL / (A1_TOUR_LENT * lr)) * (r - 1) + (t - tB) / A1_TOUR_RAPIDE;
  float b = brocheTourne(z, tours);
  float sortie = (t < tD) ? 1.0f : 1.0f - fondu(t, tD, A1_EXTINCTION);
  if (b >= 0) return b * sortie;
  if (estBrocheDecos(z)) return sortie;
  if (t < tB) return indexDans(CONTOUR, 3, z) >= 0 ? 1.0f : 0.0f;      // phase 1 : contour seul + broche
  const uint8_t ordre[5] = {Z_PLAQUES, Z_CADRE, Z_TXT_DONER, Z_TXT_KEBAB, 255};  // 255 = le contour
  for (uint8_t i = 0; i < 5; i++) {
    bool membre = (ordre[i] == 255) ? indexDans(CONTOUR, 3, z) >= 0 : z == ordre[i];
    if (membre) return fondu(t, tB + i * A1_FONDU, A1_FONDU) * sortie;
  }
  return 0.0f;
}

// Animation 2 : DONER et KEBAB s'allument en alternance + broche qui tourne lentement ; le reste allumé.
const float A2_ALTERNANCE = 2500, A2_FONDU = 500, A2_TOUR = 3000;
float animation2(uint8_t z, const Ctx& c) {
  float t = c.t * c.v;
  float b = brocheTourne(z, t / A2_TOUR);
  if (b >= 0) return b;
  float p = fmodf(t, 2 * A2_ALTERNANCE);
  float doner = (p < A2_ALTERNANCE) ? fondu(p, 0, A2_FONDU) : 1.0f - fondu(p, A2_ALTERNANCE, A2_FONDU);
  if (z == Z_TXT_DONER) return doner;
  if (z == Z_TXT_KEBAB) return 1.0f - doner;
  return 1.0f;
}

// Animation 3 : contour qui scintille (circuits 1, 2, 3 en alternance rapide) + broche qui tourne + tout allumé.
const float A3_PAS_CONTOUR = 110, A3_TOUR = 1200;
float animation3(uint8_t z, const Ctx& c) {
  float t = c.t * c.v;
  float b = brocheTourne(z, t / A3_TOUR);
  if (b >= 0) return b;
  int8_t k = indexDans(CONTOUR, 3, z);
  if (k >= 0) return ((uint32_t)(t / A3_PAS_CONTOUR) % 3 == (uint32_t)k) ? 1.0f : 0.15f;
  return 1.0f;
}

float origine(uint8_t z, const Ctx& c);

// Enchaînement : les animations se succèdent en boucle, avec un fondu enchaîné entre deux.
// Pour changer l'ordre ou la durée de chacune, modifiez cette liste (durée en ms à vitesse normale).
const float A1_TOTAL = A1_ACCEL + 5 * A1_FONDU + A1_TENUE + A1_EXTINCTION;   // un cycle complet de l'animation 1
struct Etape { FonctionEffet f; float duree; };
const Etape ENCHAINEMENT[] = {
  {animation1, 2 * A1_TOTAL},       // ≈ 27 s
  {animation2, 20000},
  {animation3, 15000},
  {origine,    15000},
};
const uint8_t NB_ETAPES = sizeof(ENCHAINEMENT) / sizeof(ENCHAINEMENT[0]);
const float FONDU_ENCHAINE = 700;

float enchainement(uint8_t z, const Ctx& c) {
  float total = 0;
  for (uint8_t i = 0; i < NB_ETAPES; i++) total += ENCHAINEMENT[i].duree;
  float t = fmodf(c.t * c.v, total), debut = 0;
  uint8_t i = 0;
  while (i < NB_ETAPES - 1 && t >= debut + ENCHAINEMENT[i].duree) debut += ENCHAINEMENT[i++].duree;
  float local = t - debut;
  Ctx c2 = c;
  c2.t = (uint32_t)(local / c.v);
  float x = ENCHAINEMENT[i].f(z, c2);
  if (local < FONDU_ENCHAINE) {                       // fondu depuis la fin de l'animation précédente
    const Etape& p = ENCHAINEMENT[(i + NB_ETAPES - 1) % NB_ETAPES];
    c2.t = (uint32_t)((p.duree + local) / c.v);
    float y = p.f(z, c2);
    x = y + (x - y) * lisse(local / FONDU_ENCHAINE);
  }
  return x;
}

// ---------------------------------------------------------------- EFFETS (appliqués à toutes les zones)

// Animation de démarrage : chaque zone s'allume progressivement en 2 s, puis la suivante
// (les précédentes restent allumées). Toutes allumées : pause 2 s, extinction douce, on recommence.
float allumageProgressif(uint8_t z, const Ctx& c) {
  float etape = c.t * c.v / 2000.0f;                  // 1 étape = 2 s à vitesse normale
  float s = fmodf(etape, c.n + 2.0f);
  if (s < c.n) return borne01(s - c.rang);           // zones déjà allumées + zone en cours
  if (s < c.n + 1) return 1.0f;                      // pause, tout allumé
  return 1.0f - (s - c.n - 1);                       // extinction douce
}

// Une seule zone à la fois : elle s'allume en 2 s, puis s'éteint quand la suivante commence.
float uneParUne(uint8_t z, const Ctx& c) {
  float s = fmodf(c.t * c.v / 2000.0f, (float)c.n);
  uint8_t cur = (uint8_t)s;
  float f = s - cur;
  if (c.rang == cur) return f;
  if (c.rang == (cur + c.n - 1) % c.n) return borne01(1.0f - f * 4);   // la précédente s'éteint vite
  return 0.0f;
}

// L'animation d'origine de l'enseigne : broche du kebab à tour de rôle, contour en chenillard, reste fixe.
float origine(uint8_t z, const Ctx& c) {
  float ph = phase(c, 2400.0f);
  if (z <= 3) return ((uint8_t)(ph * 4) == z) ? 1.0f : 0.0f;                         // Z1-Z4 : broche du kebab
  for (uint8_t k = 0; k < 3; k++)                                                      // contour
    if (z == CONTOUR[k]) return ((uint8_t)(fmodf(ph * 3.0f, 1.0f) * 3) == k) ? 1.0f : 0.0f;
  return 1.0f;                                                                         // le reste : fixe
}

float fixe(uint8_t z, const Ctx& c) { return 1.0f; }

float respiration(uint8_t z, const Ctx& c) {
  float mini = c.p * 0.5f;                            // réglage = luminosité au plus bas
  return mini + (1 - mini) * (0.5f - 0.5f * cosf(2 * PI * phase(c, 4000.0f)));
}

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

float clignotement(uint8_t z, const Ctx& c) { return phase(c, 1000.0f) < 0.5f ? 1.0f : 0.0f; }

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
  {"Toutes les animations en boucle", enchainement, nullptr,        true},    // lancée au démarrage
  {"Allumage progressif", allumageProgressif, nullptr,               false},
  {"Animation 1 : accélération", animation1, nullptr,              true},
  {"Animation 2 : DONER / KEBAB", animation2, nullptr,             true},
  {"Animation 3 : contour scintillant", animation3, nullptr,       true},
  {"Animation d'origine", origine,            nullptr,               true},
  {"Une par une",         uneParUne,          nullptr,               false},
  {"Fixe",                fixe,               nullptr,               false},
  {"Respiration",         respiration,        "Lumière au plus bas", false},
  {"Chenillard",          chenillard,         "Longueur de traînée", false},
  {"Vague",               vague,              nullptr,               false},
  {"Scintillement",       scintillement,      "Densité",             false},
  {"Clignotement",        clignotement,       nullptr,               false},
  {"Alternance",          alternance,         nullptr,               false},
  {"Remplissage",         remplissage,        nullptr,               false},
};
const uint8_t NB_EFFETS = sizeof(EFFETS) / sizeof(EFFETS[0]);
