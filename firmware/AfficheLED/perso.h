// ============================================================================
//  perso.h  -  ANIMATIONS PERSONNALISÉES (créées dans la page des réglages)
//              et ENCHAÎNEMENT en mode « Toutes les animations en boucle »
//
//  Une animation personnalisée est une suite d'actions jouées dans l'ordre :
//    - zones   : une ou plusieurs zones
//    - niveau  : 0 % = extinction, 1 … 100 % = allumage à ce niveau
//    - fondu   : durée de la transition en ms (0 = immédiat)
//    - attente : délai avant l'action suivante en ms (0 = en même temps)
//  La séquence recommence à chaque cycle, toutes zones éteintes au départ.
//  Elles sont gardées dans la mémoire de l'ESP32 (elles survivent aux mises à jour).
// ============================================================================
#pragma once
#include <Preferences.h>
#include "effets.h"

const uint8_t  NB_PERSO = 8;              // nombre d'animations personnalisées
const uint8_t  NB_ACTIONS = 40;           // actions par animation
const uint32_t BOUCLE_EXCLUE = 0;         // durée en mode boucle : pas dans la boucle
const uint32_t BOUCLE_UN_CYCLE = 1;       //                        un cycle complet (par défaut)
const uint16_t PERSO_MAGIC = 0xA51E;

struct Action { uint16_t zones; uint8_t niveau; uint8_t res; uint16_t fondu; uint16_t attente; };
struct AnimPerso {
  uint16_t magic;
  uint8_t  nb;                            // nombre d'actions (0 = emplacement libre)
  uint8_t  res;
  uint32_t cycle;                         // durée d'un cycle en ms (0 = durée de la séquence)
  uint32_t boucle;                        // durée en mode boucle (BOUCLE_EXCLUE, BOUCLE_UN_CYCLE ou ms)
  char     nom[28];
  Action   a[NB_ACTIONS];
};

AnimPerso P[NB_PERSO];
uint32_t  boucleStd[NB_EFFETS];           // durée en mode boucle des animations intégrées

// ---------------------------------------------------------------- calculs
uint32_t dureeSequence(const AnimPerso& p) {    // fin de la dernière transition
  uint32_t debut = 0, fin = 0;
  for (uint8_t i = 0; i < p.nb; i++) {
    fin = max(fin, debut + p.a[i].fondu);
    debut += p.a[i].attente;
  }
  return max(fin, debut);
}
uint32_t cyclePerso(const AnimPerso& p) {
  uint32_t c = p.cycle ? p.cycle : dureeSequence(p);
  return max(c, (uint32_t)200);
}

float evalPerso(const AnimPerso& p, uint8_t z, const Ctx& c) {
  float t = fmodf(c.t * c.v, (float)cyclePerso(p));
  float niv = 0, debut = 0;
  for (uint8_t i = 0; i < p.nb && debut <= t; i++) {
    const Action& a = p.a[i];
    if (a.zones & (1u << z)) {
      float x = a.fondu ? lisse((t - debut) / a.fondu) : 1.0f;
      niv += (a.niveau / 100.0f - niv) * x;
    }
    debut += a.attente;
  }
  return niv;
}

// numéros d'effet : 0 … NB_EFFETS-1 = intégrés ; NB_EFFETS + k = animation personnalisée k
bool effetValide(uint8_t e) { return e < NB_EFFETS || (e < NB_EFFETS + NB_PERSO && P[e - NB_EFFETS].nb > 0); }
const char* nomEffet(uint8_t e) { return e < NB_EFFETS ? EFFETS[e].nom : P[e - NB_EFFETS].nom; }
float evalEffet(uint8_t e, uint8_t z, const Ctx& c) {
  if (e < NB_EFFETS) return EFFETS[e].f(z, c);
  if (effetValide(e)) return evalPerso(P[e - NB_EFFETS], z, c);
  return 0;
}
float cycleEffet(uint8_t e) { return e < NB_EFFETS ? EFFETS[e].cycle : cyclePerso(P[e - NB_EFFETS]); }
uint32_t boucleEffet(uint8_t e) { return e < NB_EFFETS ? boucleStd[e] : P[e - NB_EFFETS].boucle; }

// ---------------------------------------------------------------- enchaînement
// Les animations intégrées puis personnalisées se succèdent, chacune pendant sa durée en mode boucle,
// avec un fondu enchaîné entre deux.
const float FONDU_ENCHAINE = 700;

float enchainement(uint8_t z, const Ctx& c) {
  uint8_t id[NB_EFFETS + NB_PERSO];
  float   du[NB_EFFETS + NB_PERSO], total = 0;
  uint8_t n = 0;
  for (uint8_t e = 1; e < NB_EFFETS + NB_PERSO; e++) {
    if (!effetValide(e) || (e < NB_EFFETS && !EFFETS[e].animation)) continue;
    uint32_t b = boucleEffet(e);
    if (b == BOUCLE_EXCLUE) continue;
    float d = (b == BOUCLE_UN_CYCLE) ? cycleEffet(e) : b;
    if (d < 500) d = 500;
    id[n] = e; du[n] = d; total += d; n++;
  }
  if (!n) return 0;
  float t = fmodf(c.t * c.v, total), debut = 0;
  uint8_t i = 0;
  while (i < n - 1 && t >= debut + du[i]) debut += du[i++];
  float local = t - debut;
  Ctx c2 = c;
  c2.t = (uint32_t)(local / c.v);
  float x = evalEffet(id[i], z, c2);
  if (n > 1 && local < FONDU_ENCHAINE) {              // fondu depuis la fin de l'animation précédente
    uint8_t j = (i + n - 1) % n;
    c2.t = (uint32_t)((du[j] + local) / c.v);
    float y = evalEffet(id[j], z, c2);
    x = y + (x - y) * lisse(local / FONDU_ENCHAINE);
  }
  return x;
}

// ---------------------------------------------------------------- mémoire
void persoVide(AnimPerso& p) { memset(&p, 0, sizeof(p)); p.magic = PERSO_MAGIC; p.boucle = BOUCLE_UN_CYCLE; }

// Animation 5 (fournie comme exemple modifiable) : contour de la broche + décos, puis DONER, cadre,
// plaques, Kebab 1 → 4 ; plaques + broche off, cadre off ; KEBAB ; plaques + cadre ; broche entière.
void persoParDefaut() {
  for (uint8_t k = 0; k < NB_PERSO; k++) persoVide(P[k]);
  AnimPerso& p = P[0];
  strlcpy(p.nom, "Animation 5 : allumages en cascade", sizeof(p.nom));
  const uint16_t K = (1 << KEBAB[0]) | (1 << KEBAB[1]) | (1 << KEBAB[2]) | (1 << KEBAB[3]);
  const Action A[] = {
    {(uint16_t)((1 << Z_BROCHE) | (1 << Z_DECOS)), 100, 0, 400, 1000},
    {(uint16_t)(1 << Z_TXT_DONER), 100, 0, 250, 300},
    {(uint16_t)(1 << Z_CADRE),     100, 0, 250, 300},
    {(uint16_t)(1 << Z_PLAQUES),   100, 0, 250, 300},
    {(uint16_t)(1 << KEBAB[0]),    100, 0, 250, 300},
    {(uint16_t)(1 << KEBAB[1]),    100, 0, 250, 300},
    {(uint16_t)(1 << KEBAB[2]),    100, 0, 250, 300},
    {(uint16_t)(1 << KEBAB[3]),    100, 0, 250, 1100},
    {(uint16_t)((1 << Z_PLAQUES) | K), 0, 0, 250, 300},
    {(uint16_t)(1 << Z_CADRE),     0,   0, 250, 300},
    {(uint16_t)(1 << Z_TXT_KEBAB), 100, 0, 250, 300},
    {(uint16_t)((1 << Z_PLAQUES) | (1 << Z_CADRE)), 100, 0, 250, 300},
    {K,                100, 0, 250, 2750},
    {0x3FFF,           0,   0, 800, 800},             // extinction douce de tout
  };
  p.nb = sizeof(A) / sizeof(A[0]);
  memcpy(p.a, A, sizeof(A));
}

void chargerPerso() {
  Preferences pr;
  pr.begin("perso", true);
  bool existe = pr.isKey("p0");
  for (uint8_t k = 0; k < NB_PERSO && existe; k++) {
    char cle[4] = {'p', char('0' + k), 0};
    if (pr.getBytes(cle, &P[k], sizeof(AnimPerso)) != sizeof(AnimPerso) || P[k].magic != PERSO_MAGIC) persoVide(P[k]);
    if (P[k].nb > NB_ACTIONS) P[k].nb = 0;
    P[k].nom[sizeof(P[k].nom) - 1] = 0;
  }
  for (uint8_t e = 0; e < NB_EFFETS; e++) boucleStd[e] = BOUCLE_UN_CYCLE;
  if (pr.getBytesLength("bs") == sizeof(boucleStd)) pr.getBytes("bs", boucleStd, sizeof(boucleStd));
  pr.end();
  if (!existe) persoParDefaut();
}
void sauverPerso(int8_t k) {              // k = emplacement, -1 = durées des animations intégrées
  Preferences pr;
  pr.begin("perso", false);
  if (k < 0) pr.putBytes("bs", boucleStd, sizeof(boucleStd));
  else {
    for (uint8_t i = 0; i < NB_PERSO; i++) {           // au 1er enregistrement, on écrit tous les emplacements
      char cle[4] = {'p', char('0' + i), 0};
      if (i == k || !pr.isKey(cle)) pr.putBytes(cle, &P[i], sizeof(AnimPerso));
    }
  }
  pr.end();
}
