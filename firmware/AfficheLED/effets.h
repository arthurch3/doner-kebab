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
//  Les animations de l'enseigne (scènes) se décrivent plus simplement en tableau : voir scenes.h.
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

// ---------------------------------------------------------------- ANIMATIONS (scènes) : voir scenes.h
#include "scenes.h"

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

// Alternance en 4 états (0,6 s chacun à vitesse normale) ; contour de la broche et décos toujours allumés :
//   1 = contour 1 + Kebab 1 et 3 + plaques + DONER ; 2 = contour 2 à la place du contour 1, reste inchangé ;
//   3 = contour 3 + Kebab 2 et 4 + cadre bleu + KEBAB ; 4 = contour 2 à la place du contour 3, reste inchangé.
float alternance(uint8_t z, const Ctx& c) {
  if (z == Z_BROCHE || z == Z_DECOS) return 1.0f;
  uint8_t e = (uint8_t)(phase(c, 2400.0f) * 4) & 3;          // état 0..3
  int8_t k = indexDans(CONTOUR, 3, z);
  if (k >= 0) { static const int8_t C[4] = {0, 1, 2, 1}; return C[e] == k ? 1.0f : 0.0f; }
  bool groupeA = z == KEBAB[0] || z == KEBAB[2] || z == Z_PLAQUES || z == Z_TXT_DONER;   // états 1 et 2
  bool groupeB = z == KEBAB[1] || z == KEBAB[3] || z == Z_CADRE || z == Z_TXT_KEBAB;     // états 3 et 4
  return (e < 2 ? groupeA : groupeB) ? 1.0f : 0.0f;
}

float remplissage(uint8_t z, const Ctx& c) {
  float pos = phase(c, 4000.0f) * (c.n + 1);
  return (c.rang < pos && pos < c.n + 0.999f) ? 1.0f : 0.0f;
}

// ---------------------------------------------------------------- LISTE DES ANIMATIONS
// L'ordre est celui de la page web. La première est jouée au démarrage (modifiable dans la page des réglages).
// Mode par défaut : DONER, texte KEBAB et contour de la broche allumés, vague sur Kebab 1 → 4
// (un tour en 1,6 s), plaques rouges en on / off (0,6 s allumées, 0,6 s éteintes). Le reste est éteint.
float modeEnseigne(uint8_t z, const Ctx& c) {
  if (z == Z_TXT_DONER || z == Z_TXT_KEBAB || z == Z_BROCHE) return 1.0f;
  int8_t k = indexDans(KEBAB, 4, z);
  if (k >= 0) {
    float d = fmodf(phase(c, 1600.0f) - k / 4.0f + 1.0f, 1.0f);
    if (d > 0.5f) d = 1.0f - d;
    return lisse(1.0f - d / 0.375f);
  }
  if (z == Z_PLAQUES) {
    float p = phase(c, 1200.0f);                      // 0..0,5 allumées, 0,5..1 éteintes, fondus courts
    return p < 0.5f ? lisse(p / 0.07f) : 1.0f - lisse((p - 0.5f) / 0.07f);
  }
  return 0.0f;
}

// Mode couleur : chaque couleur de LED s'allume à son tour (1 s, fondus courts), le reste éteint.
//   bleu = contours 1-3 + cadre ; rouge = DONER, KEBAB, plaques ; orange = broche + contour de la broche ;
//   vert = décos.
float modeCouleur(uint8_t z, const Ctx& c) {
  int8_t g = -1;
  if (indexDans(CONTOUR, 3, z) >= 0 || z == Z_CADRE) g = 0;
  else if (z == Z_TXT_DONER || z == Z_TXT_KEBAB || z == Z_PLAQUES) g = 1;
  else if (indexDans(KEBAB, 4, z) >= 0 || z == Z_BROCHE) g = 2;
  else if (z == Z_DECOS) g = 3;
  if (g < 0) return 0.0f;
  float p = phase(c, 4000.0f) * 4 - g;               // 0..1 pendant le tour de cette couleur
  if (p < 0 || p >= 1) return 0.0f;
  return min(lisse(p / 0.12f), 1.0f - lisse((p - 0.88f) / 0.12f));
}

const Effet EFFETS[] = {
  {"Mode enseigne (par défaut)", modeEnseigne, nullptr,          true},    // lancé au démarrage
  {"Toutes les animations en boucle", enchainement, nullptr,        true},
  {"Mode couleur",        modeCouleur,        nullptr,               true},
  {SCENES[0].nom,         scene<0>,           nullptr,               true},
  {SCENES[1].nom,         scene<1>,           nullptr,               true},
  {SCENES[2].nom,         scene<2>,           nullptr,               true},
  {SCENES[3].nom,         scene<3>,           nullptr,               true},
  {"Fixe",                fixe,               nullptr,               false},
  {"Chenillard",          chenillard,         "Longueur de traînée", false},
  {"Vague",               vague,              nullptr,               false},
  {"Scintillement",       scintillement,      "Densité",             false},
  {"Alternance",          alternance,         nullptr,               false},
  {"Remplissage",         remplissage,        nullptr,               false},
};
const uint8_t NB_EFFETS = sizeof(EFFETS) / sizeof(EFFETS[0]);
