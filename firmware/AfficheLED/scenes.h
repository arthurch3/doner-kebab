// ============================================================================
//  scenes.h  -  LES ANIMATIONS DE L'ENSEIGNE, décrites comme un tableau
//
//  Chaque animation est une liste d'étapes, une par ligne, comme dans le tableau
//  « Animations de l'enseigne » :
//
//    { zones, effet, début, durée, fondu entrée, fondu sortie, vitesse, vitesse fin }
//
//    zones   : une zone ou plusieurs reliées par |  (ex. CONTOUR_BROCHE | DECOS)
//    effet   : ON      la zone s'allume (fondu entrée) et reste allumée
//              OFF     la zone s'éteint (fondu sortie) et reste éteinte
//              ON_OFF  la zone s'allume, reste allumée, puis s'éteint ; tout tient dans « durée »
//              VAGUE, SCINTILLEMENT, ALTERNANCE : effets sur plusieurs zones pendant « durée »,
//                        avec fondu d'entrée et de sortie de l'ensemble ; la zone est éteinte après
//              CLIGNOTEMENT : les zones clignotent ensemble pendant « durée », puis restent allumées
//    début, durée, fondus : en secondes depuis le début de l'animation
//    vitesse : VAGUE = durée d'un passage (s) ; ALTERNANCE = durée d'un tour de toutes les zones ;
//              SCINTILLEMENT = durée d'une étincelle ; CLIGNOTEMENT = durée d'un clignotement (allumé + éteint)
//              0 = valeur par défaut (un seul passage sur toute la durée ; 0,35 s ; 0,5 s)
//    vitesse fin : 0 = vitesse constante ; sinon la vitesse change progressivement jusqu'à cette valeur
//
//  Les étapes peuvent se chevaucher (« en même temps ») : pour une même zone, l'étape qui commence
//  le plus tard l'emporte. L'animation dure jusqu'à la fin de sa dernière étape.
// ============================================================================
#pragma once

// ---- zones (noms du tableau)
const uint16_t KEBAB1 = 1 << KEBAB[0], KEBAB2 = 1 << KEBAB[1], KEBAB3 = 1 << KEBAB[2], KEBAB4 = 1 << KEBAB[3];
const uint16_t BROCHE = KEBAB1 | KEBAB2 | KEBAB3 | KEBAB4;              // Kebab 1 → 4, dans l'ordre de rotation
const uint16_t CONTOUR1 = 1 << CONTOUR[0], CONTOUR2 = 1 << CONTOUR[1], CONTOUR3 = 1 << CONTOUR[2];
const uint16_t CONTOURS = CONTOUR1 | CONTOUR2 | CONTOUR3;               // les 3 contours bleus
const uint16_t TEXTE_KEBAB = 1 << Z_TXT_KEBAB, TEXTE_DONER = 1 << Z_TXT_DONER;
const uint16_t CADRE = 1 << Z_CADRE, PLAQUES = 1 << Z_PLAQUES;
const uint16_t CONTOUR_BROCHE = 1 << Z_BROCHE, DECOS = 1 << Z_DECOS;
const uint16_t TOUT = 0x3FFF;

// ordre des zones pour VAGUE, ALTERNANCE (et le sens de rotation de la broche)
const uint8_t ORDRE_ZONES[NZ] = {Z_PLAQUES, Z_CADRE, Z_TXT_DONER, Z_TXT_KEBAB, CONTOUR[0], CONTOUR[1], CONTOUR[2],
                                 KEBAB[0], KEBAB[1], KEBAB[2], KEBAB[3], Z_BROCHE, Z_DECOS, 7};

enum TypeEffet : uint8_t { ON, OFF, ON_OFF, VAGUE, SCINTILLEMENT, ALTERNANCE, CLIGNOTEMENT };
struct Etape { uint16_t zones; TypeEffet effet; float debut, duree, fIn, fOut, vitesse, vitesseFin; };
struct Scene { const char* nom; const Etape* etapes; uint8_t nb; };

// ============================================================================
//  LES ANIMATIONS  (recopiées du tableau « Animations de l'enseigne » par gen/tableau_vers_scenes.py)
// ============================================================================
const Etape ANIM1[] = {   // Animation 1
  // zones                                       effet          début  durée  f.in   f.out  vitesse v.fin
  {CONTOUR_BROCHE | DECOS,                        ON_OFF,        0    , 2    , 0.2  , 0.1  , 0    , 0    },
  {BROCHE,                                        VAGUE,         0    , 2    , 0.2  , 0.1  , 0.8  , 0.15 },
  {PLAQUES,                                       ON_OFF,        2    , 0.2  , 0    , 0    , 0    , 0    },
  {CADRE,                                         ON_OFF,        2.2  , 0.2  , 0    , 0    , 0    , 0    },
  {CONTOURS,                                      ON_OFF,        2.4  , 0.2  , 0    , 0    , 0    , 0    },
  {TEXTE_DONER,                                   ON_OFF,        2.6  , 0.2  , 0    , 0    , 0    , 0    },
  {TEXTE_KEBAB,                                   ON_OFF,        2.6  , 0.2  , 0    , 0    , 0    , 0    },
  {TOUT,                                          ON_OFF,        2.8  , 2.2  , 0.5  , 0.2  , 0    , 0    },
};

const Etape ANIM2[] = {   // Animation 2
  // zones                                       effet          début  durée  f.in   f.out  vitesse v.fin
  {CONTOURS,                                      VAGUE,         0    , 5    , 0.3  , 0.3  , 1.5  , 0    },
  {CONTOUR_BROCHE | DECOS,                        ON_OFF,        0    , 5    , 0.3  , 0.3  , 0    , 0    },
  {BROCHE,                                        VAGUE,         0    , 5    , 0.3  , 0.3  , 1.6  , 0    },
  {TEXTE_DONER | TEXTE_KEBAB | CADRE | PLAQUES,   ALTERNANCE,    0    , 5    , 0.3  , 0.3  , 2    , 0    },
};

const Etape ANIM3[] = {   // Animation 3
  // zones                                       effet          début  durée  f.in   f.out  vitesse v.fin
  {TEXTE_DONER | TEXTE_KEBAB,                     CLIGNOTEMENT,  0    , 1.5  , 0    , 0    , 0.1  , 0.5  },
  {CONTOUR_BROCHE | DECOS,                        ON,            1.5  , 3.5  , 0.1  , 0    , 0    , 0    },
  {BROCHE,                                        VAGUE,         2    , 4    , 0    , 0    , 1    , 0    },
  {PLAQUES,                                       ON,            2.5  , 2.5  , 0.1  , 0    , 0    , 0    },
  {CADRE,                                         ON,            3    , 2.5  , 0.1  , 0    , 0    , 0    },
  {CONTOURS,                                      ON,            3.5  , 2.5  , 0.1  , 0    , 0    , 0    },
};

const Etape ANIM4[] = {   // Animation 4
  // zones                                       effet          début  durée  f.in   f.out  vitesse v.fin
  {CONTOURS,                                      ALTERNANCE,    0    , 1    , 0    , 0    , 0    , 0    },
  {CONTOURS,                                      ON_OFF,        1    , 0.2  , 0    , 0    , 1    , 0    },
  {CADRE,                                         ON_OFF,        1.2  , 0.2  , 0    , 0    , 0    , 0    },
  {PLAQUES,                                       ON_OFF,        1.4  , 0.2  , 0    , 0    , 0    , 0    },
  {CONTOUR_BROCHE,                                ON_OFF,        1.6  , 0.2  , 0    , 0    , 0    , 0    },
  {DECOS,                                         ON_OFF,        1.8  , 0.2  , 0    , 0    , 0    , 0    },
  {BROCHE,                                        ON_OFF,        2    , 0.2  , 0    , 0    , 0    , 0    },
  {TEXTE_DONER | TEXTE_KEBAB,                     ON,            2.2  , 0.5  , 0.2  , 0    , 0    , 0    },
  {BROCHE | CONTOUR_BROCHE | DECOS,               ON,            2.7  , 1    , 0.2  , 0    , 0    , 0    },
  {CONTOURS,                                      VAGUE,         3.7  , 1.5  , 0    , 0    , 1    , 0    },
};

const Scene SCENES[] = {
  {"Animation 1", ANIM1, sizeof(ANIM1) / sizeof(Etape)},
  {"Animation 2", ANIM2, sizeof(ANIM2) / sizeof(Etape)},
  {"Animation 3", ANIM3, sizeof(ANIM3) / sizeof(Etape)},
  {"Animation 4", ANIM4, sizeof(ANIM4) / sizeof(Etape)},
};

const uint8_t NB_SCENES = sizeof(SCENES) / sizeof(SCENES[0]);

// ============================================================================
//  moteur (rien à modifier ci-dessous)
// ============================================================================
float dureeScene(const Scene& s) {                    // secondes
  float d = 0;
  for (uint8_t i = 0; i < s.nb; i++) {
    const Etape& e = s.etapes[i];
    float f = e.debut + max(e.duree, (e.effet == ON) ? e.fIn : (e.effet == OFF) ? e.fOut : 0.0f);
    if (f > d) d = f;
  }
  return d > 0.2f ? d : 0.2f;
}

// position dans l'effet (en « passages ») après u secondes, vitesse éventuellement variable
static float passages(const Etape& e, float u) {
  float p0 = e.vitesse;
  if (p0 <= 0) p0 = (e.effet == SCINTILLEMENT) ? 0.35f : (e.effet == CLIGNOTEMENT) ? 0.5f : (e.duree > 0 ? e.duree : 1.0f);
  if (p0 < 0.02f) p0 = 0.02f;
  if (e.vitesseFin <= 0.02f || fabsf(e.vitesseFin - p0) < 0.001f || e.duree <= 0) return u / p0;
  float k = e.vitesseFin / p0, lk = logf(k);          // période qui varie de façon exponentielle
  float x = u / e.duree;
  if (x > 1) return e.duree / p0 * (1 - powf(k, -1.0f)) / lk + (u - e.duree) / e.vitesseFin;
  return e.duree / p0 * (1 - powf(k, -x)) / lk;
}

// niveau d'une zone pour un effet à plusieurs zones (r = rang de la zone dans le groupe, n = taille)
static float effetGroupe(const Etape& e, uint8_t r, uint8_t n, float u, uint8_t z) {
  float ph = passages(e, u);
  switch (e.effet) {
    case CLIGNOTEMENT: return fmodf(ph, 1.0f) < 0.5f ? 1.0f : 0.0f;
    case VAGUE: {                                     // chaque zone brille à son tour, en se chevauchant
      float d = fmodf(ph - (float)r / n + 100.0f, 1.0f);
      if (d > 0.5f) d = 1.0f - d;
      return lisse(1.0f - d / 0.375f);
    }
    case ALTERNANCE: {                                // une zone à la fois, transitions courtes
      float pos = fmodf(ph, 1.0f) * n;                // position dans le tour, en zones
      float d = fmodf(pos - r + n, (float)n);         // 0..1 : c'est son tour
      float tr = 0.12f;                               // part du temps consacrée au fondu
      if (d < 1) return d < tr ? lisse(d / tr) : 1.0f;
      if (d < 1 + tr) return 1.0f - lisse((d - 1) / tr);
      return 0;
    }
    case SCINTILLEMENT: {
      uint32_t k = (uint32_t)ph;
      float f = ph - k, a = hasard(z, k), b = hasard(z, k + 1);
      float x = a + (b - a) * f;
      return x > 0.55f ? 1.0f : 0.1f + x * 0.4f;
    }
    default: return 1.0f;                             // ON_OFF
  }
}

float evalScene(const Scene& s, uint8_t z, float t) {   // t en secondes
  float niv = 0;
  for (uint8_t i = 0; i < s.nb; i++) {
    const Etape& e = s.etapes[i];
    if (!(e.zones & (1u << z)) || t < e.debut) continue;
    float u = t - e.debut;
    if (e.effet == ON)  { niv += (1 - niv) * (e.fIn > 0 ? lisse(u / e.fIn) : 1.0f); continue; }
    if (e.effet == OFF) { niv *= 1 - (e.fOut > 0 ? lisse(u / e.fOut) : 1.0f); continue; }
    if (u >= e.duree)   { niv = (e.effet == CLIGNOTEMENT) ? 1.0f : 0.0f; continue; }   // fin de l'étape
    uint8_t r = 0, n = 0;                             // rang de la zone dans le groupe, selon ORDRE_ZONES
    for (uint8_t b = 0; b < NZ; b++) {
      uint8_t zb = ORDRE_ZONES[b];
      if (e.zones & (1u << zb) && ZONE_UTILISEE[zb]) { if (zb == z) r = n; n++; }
    }
    float x = effetGroupe(e, r, n ? n : 1, u, z);
    float in  = e.fIn  > 0 ? lisse(u / e.fIn) : 1.0f;
    float out = (e.fOut > 0 && e.effet != CLIGNOTEMENT) ? lisse((e.duree - u) / e.fOut) : 1.0f;
    niv = niv + (x - niv) * in;                       // fondu d'entrée depuis le niveau précédent
    niv *= out;                                       // fondu de sortie vers 0
  }
  return niv;
}

template <uint8_t N> float scene(uint8_t z, const Ctx& c) {
  float d = dureeScene(SCENES[N]);
  return evalScene(SCENES[N], z, fmodf(c.t * c.v / 1000.0f, d));
}

// Mode boucle : chaque animation est jouée une fois, puis la suivante, avec un court fondu enchaîné.
const float FONDU_ENCHAINE = 0.4f;
float enchainement(uint8_t z, const Ctx& c) {
  float total = 0;
  for (uint8_t i = 0; i < NB_SCENES; i++) total += dureeScene(SCENES[i]);
  float t = fmodf(c.t * c.v / 1000.0f, total), debut = 0;
  uint8_t i = 0;
  while (i < NB_SCENES - 1 && t >= debut + dureeScene(SCENES[i])) debut += dureeScene(SCENES[i++]);
  float local = t - debut;
  float x = evalScene(SCENES[i], z, local);
  if (NB_SCENES > 1 && local < FONDU_ENCHAINE) {
    const Scene& p = SCENES[(i + NB_SCENES - 1) % NB_SCENES];
    float y = evalScene(p, z, dureeScene(p) - 0.001f);
    x = y + (x - y) * lisse(local / FONDU_ENCHAINE);
  }
  return x;
}
