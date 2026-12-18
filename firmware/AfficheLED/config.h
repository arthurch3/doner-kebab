// ============================================================================
//  config.h  -  matériel de la carte "Affiche LED ESP32 v3" (14 zones)
//  Ne modifiez les broches que si la carte change : elles sont câblées sur le PCB.
// ============================================================================
#pragma once
#include <Arduino.h>

#define VERSION_PROGRAMME "5.13"

const uint8_t NZ = 14;                                     // Z1 … Z14
// Z1..Z7 = rangée de borniers du haut, Z8..Z14 = rangée du bas
const uint8_t ZONE_PINS[NZ] = {16, 17, 18, 19, 21, 22, 23, 25, 26, 27, 32, 33, 4, 14};

// Câblage de l'enseigne (v4.3) : seul le canal Z8 de la carte n'est pas utilisé.
//   Z1-Z4 kebab ; Z5 contour 2 ; Z6 contour 1 ; Z7 contour 3 ; Z9 KEBAB ; Z10 DONER ; Z11 cadre bleu ; Z12 plaques ;
//   Z13 contour de la broche ; Z14 déco rouge + déco verte, en série.
const bool ZONE_UTILISEE[NZ] = {true, true, true, true, true, true, true, false, true, true, true, true, true, true};

// noms par défaut (modifiables dans la page web)
const char* const NOMS_DEFAUT[NZ] = {"Kebab 1", "Kebab 2", "Kebab 3", "Kebab 4",
                                     "Contour 2", "Contour 1", "Contour 3", "(libre)",
                                     "Texte KEBAB", "Texte DONER", "Cadre bleu", "Plaques chauff.",
                                     "Contour broche", "Decos"};

// groupes de zones utilisés par les animations (indices : 0 = Z1 … 13 = Z14)
const uint8_t KEBAB[4]    = {0, 1, 2, 3};        // Z1-Z4 : les 4 parties de la broche du kebab (dans l'ordre de rotation)
const uint8_t CONTOUR[3]  = {5, 4, 6};           // contour 1 = Z6, contour 2 = Z5, contour 3 = Z7
const uint8_t Z_TXT_KEBAB = 8;                   // Z9  : texte KEBAB
const uint8_t Z_TXT_DONER = 9;                   // Z10 : texte DONER
const uint8_t Z_CADRE     = 10;                  // Z11 : cadre bleu
const uint8_t Z_PLAQUES   = 11;                  // Z12 : plaques chauffantes
const uint8_t Z_BROCHE    = 12;                  // Z13 : contour de la broche (toujours associé aux décos)
const uint8_t Z_DECOS     = 13;                  // Z14 : déco rouge + déco verte

// chaleur dégagée sur la carte par chaque zone à 100 % sous 230 V (simulation SPICE avec ce câblage)
// Pondération par défaut : luminosité maximale de chaque zone, en % (réglable ensuite dans la page Réglages).
//                              K1   K2   K3   K4   C1  C2  C3  libre KB  DO   CA  PL   BR   DE
const uint8_t MAX_DEFAUT_PCT[] = {100, 100, 100, 100, 80, 80, 80, 100,  90, 100, 80, 100, 100, 60};

const float CHALEUR_W[NZ] = {1.61f, 1.64f, 1.64f, 1.61f, 1.55f, 1.55f, 1.52f,
                             0.0f, 0.82f, 0.74f, 0.44f, 1.04f, 1.04f, 1.30f};
const uint8_t LIMITE_DEFAUT_W = 11;          // limite de chaleur par défaut (W) ; 0 = aucune

const uint8_t  BTN_PIN  = 13;                // bouton facultatif vers GND
const uint32_t PWM_FREQ = 2000;              // Hz
const uint8_t  PWM_BITS = 12;                // 0..4095
const uint16_t PWM_MAX  = (1u << PWM_BITS) - 1;

const char* const HOSTNAME = "affiche-led";  // -> http://affiche-led.local
const char* const AP_SSID  = "Affiche-LED";  // réseau de secours si la box est injoignable
const char* const AP_PASS  = "affiche123";
const char* const TZ_PARIS = "CET-1CEST,M3.5.0,M10.5.0/3";
