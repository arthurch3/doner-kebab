# Enseigne DONER KEBAB pilotée par ESP32

Ce projet remplace l'électronique d'origine d'une enseigne LED par une carte conçue sur mesure. La carte est alimentée en 230 V et pilote **14 canaux** de LEDs avec un ESP32 : marche/arrêt, luminosité et animations de chaque zone, depuis une page web en Wi-Fi.

Seules les LEDs et leurs fils sont conservés.

| Dossier | Contenu |
|---|---|
| [`firmware/AfficheLED`](firmware/AfficheLED) | programme Arduino de l'ESP32 : page web, animations, pondération des zones, mise à jour par Wi-Fi |
| [`pcb`](pcb) | carte v3, 14 canaux : projet KiCad, fichiers de fabrication JLCPCB (Gerber, BOM, CPL), schéma PDF, scripts de génération |
| [`boitier`](boitier) | boîtier imprimé en 3D : OpenSCAD paramétrique et STL (base PG7 + PG11 ou PG13.5, couvercle) |
| [`simulation`](simulation) | simulation électrique SPICE des canaux et simulation 3D de la carte dans le boîtier |
| [`docs`](docs) | câblage de l'enseigne, programme, carte et commande JLCPCB |

## Démarrage rapide

1. **Carte** : envoyez à JLCPCB (assemblage Economic) les fichiers de `pcb/fabrication-jlcpcb/`. Voir [docs/carte-et-commande-jlcpcb.md](docs/carte-et-commande-jlcpcb.md).
2. **Boîtier** : imprimez en PETG ou ASA `boitier/boitier_v3_base_PG7_PG11.stl` (ou la version PG13.5) et `boitier/boitier_v3_couvercle.stl`. Il faut un plateau d'au moins 240 mm. Visserie : vis M3 et inserts laiton (perçages de 4 mm).
3. **Câblage** : suivez [docs/cablage.md](docs/cablage.md).
4. **Programme** : copiez `firmware/AfficheLED/secrets.example.h` en `secrets.h`, remplissez-le, puis téléversez. Voir [docs/programme.md](docs/programme.md).
5. Ouvrez **http://affiche-led.local**. Les réglages sont dans **/reglages**.

## Caractéristiques de la carte

- 14 canaux à courant constant (≈ 10 mA crête), avec 2 résistances ballast par canal dimensionnées pour chaque zone.
- Isolation de 6 mm entre le secteur et l'ESP32, avec photocoupleurs TLP250H et alimentation isolée HLK-5M05.
- Variation de luminosité par PWM à 2 kHz, avec correction gamma et limite de chaleur logicielle (11 W par défaut ; 18,7 W si tout est à 100 %).

## Sécurité

La carte, les LEDs et tous leurs fils sont **au potentiel du secteur** dès que l'enseigne est branchée, même éteinte depuis la page web.
- Utilisez une protection différentielle de 30 mA ou moins.
- Débranchez avant toute intervention.
- Faites les premiers essais avec une lampe à incandescence en série.
