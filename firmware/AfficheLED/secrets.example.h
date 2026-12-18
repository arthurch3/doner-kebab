// ============================================================================
//  secrets.example.h  -  MODÈLE. Copiez ce fichier en « secrets.h » et remplissez-le.
//  secrets.h est ignoré par git : vos mots de passe ne sont jamais publiés.
// ============================================================================
#pragma once

#define WIFI_SSID   "nom-du-wifi"
#define WIFI_PASS   "mot-de-passe-du-wifi"

// Mot de passe des mises à jour par le Wi-Fi (IDE Arduino) et de la page /reglages (utilisateur "admin")
#define OTA_PASS    "choisissez-un-mot-de-passe"

// Adresse IP fixe (facultatif). Le plus simple : bail DHCP statique dans la box, et laisser 0 ici.
#define IP_FIXE     0
#define IP_ADRESSE  192, 168, 1, 50
#define IP_PASSERELLE 192, 168, 1, 254
#define IP_MASQUE   255, 255, 255, 0
