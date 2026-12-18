# Programme de l'ESP32 (v5)

## Ce que fait le programme

- **Wi-Fi** : il se connecte au Wi-Fi défini dans `secrets.h`.
- **Page de commande**, toujours à la même adresse, **http://affiche-led.local**, avec :
  - un gros bouton marche/arrêt ;
  - la luminosité générale ;
  - les **animations** : les 3 scènes de l'enseigne, l'animation d'origine, et toutes les animations en boucle ;
  - les **effets** : allumage progressif, chenillard, vague, scintillement…, avec leur vitesse et leur réglage.
- **Page des réglages**, à **http://affiche-led.local/reglages** (utilisateur `admin`, mot de passe `OTA_PASS`), avec :
  - la **pondération de chaque zone** : maximum et minimum, pour égaliser les luminosités ;
  - un bouton « Tester » qui allume une zone seule pendant 20 s, et un bouton « Comparer » qui allume tout ;
  - les noms des zones et leur activation ;
  - l'animation lancée au démarrage, la limite de chaleur (11 W par défaut) et la programmation horaire ;
  - **l'envoi d'un nouveau programme** (fichier `.bin`).
- **Au démarrage** : toutes les animations s'enchaînent en boucle.
- **Réseau de secours** : si le Wi-Fi est injoignable pendant 20 s, l'ESP32 crée le réseau `Affiche-LED` (mot de passe `affiche123`). La page est alors à http://192.168.4.1.

## Chaîne de calcul d'une zone

```
animation (0 → 1)  →  pondération de la zone (min … max)  →  × luminosité générale
                    →  correction gamma 2,2  →  limite de chaleur  →  sortie PWM 2 kHz
```

## Les animations

| Animation | Déroulement |
|---|---|
| **Toutes en boucle** | animation 1 (2 cycles) → 2 (20 s) → 3 (15 s) → d'origine (15 s), avec un fondu enchaîné entre chacune |
| **1 : accélération** | Contour bleu allumé et broche qui tourne de plus en plus vite (8 s). Puis fondus rapides successifs : plaques, cadre, DONER, KEBAB, contour. Tout reste allumé 2,5 s, puis tout s'éteint doucement. |
| **2 : DONER / KEBAB** | DONER et KEBAB s'allument en alternance, avec fondus. La broche tourne lentement, le reste est allumé. |
| **3 : contour scintillant** | Les 3 circuits du contour clignotent à tour de rôle, la broche tourne et tout le reste est allumé. |
| **D'origine** | Kebab à tour de rôle et contour en chenillard, comme l'électronique d'origine. |

Quelques définitions :
- **Broche qui tourne** : fondus rapides sur les parties Kebab 1 → 4, qui se chevauchent.
- **Contour** : les 3 circuits bleus du contour.
- Le **contour de la broche** est toujours associé aux décorations.

Les durées sont des constantes en haut de chaque animation, dans `effets.h` : `A1_ACCEL`, `A2_TOUR`… On peut les modifier facilement.

## Les fichiers

| Fichier | Rôle |
|---|---|
| `AfficheLED.ino` | programme principal : Wi-Fi, pages web, moteur d'animation |
| `effets.h` | **les animations et les effets** : c'est ici qu'on en ajoute ou qu'on en modifie |
| `config.h` | broches de la carte, groupes de zones (câblage), noms, chaleur de chaque canal |
| `page.h` | pages web |
| `secrets.h` | Wi-Fi et mots de passe : **à créer** à partir de `secrets.example.h`. Ce fichier n'est pas dans git. |

## Installation

1. Copiez `secrets.example.h` en `secrets.h`, puis remplissez-le.
2. Dans l'IDE Arduino 2 :
   - ajoutez le cœur **esp32 by Espressif Systems** (URL : `https://espressif.github.io/arduino-esp32/package_esp32_index.json`) ;
   - **Carte** : *ESP32 Dev Module* ;
   - **Partition Scheme** : *Minimal SPIFFS (1.9MB APP with OTA)*.
3. Premier téléversement par USB, avec l'ESP32 retiré de la carte de l'enseigne.
4. Les mises à jour suivantes se font par le Wi-Fi, au choix :
   - depuis l'IDE Arduino, en choisissant le port réseau `affiche-led` ;
   - en envoyant le fichier `AfficheLED.ino.bin` depuis la page des réglages (*Croquis > Exporter les binaires compilés* pour le créer).

En ligne de commande :

```sh
arduino-cli compile --fqbn "esp32:esp32:esp32:PartitionScheme=min_spiffs" --output-dir build firmware/AfficheLED
```

## Ajouter une animation

Le mode d'emploi est en haut de `effets.h`. Une animation est une fonction qui renvoie, pour une zone et un instant donnés, un niveau entre 0 et 1. Pour l'ajouter, une ligne dans `EFFETS[]` suffit ; mettez le dernier champ à `true` pour la ranger dans la section « Animations ». Pour l'inclure dans la boucle de démarrage, ajoutez-la aussi dans `ENCHAINEMENT[]`.

## API

| Adresse | Effet |
|---|---|
| `/api/etat` | état complet (JSON) |
| `/api/effets` | liste des animations et des effets |
| `/api/set?effet=2` | lance l'animation ou l'effet n° 2 (la numérotation commence à 0) |
| `/api/set?master=128` | luminosité générale à 50 % |
| `/api/set?power=0` | éteint l'enseigne |
| `/api/set?z4x=200` | maximum de la zone Z5 (les zones sont numérotées à partir de 0) |
| `/api/set?z4n=20` | minimum de la zone Z5 |
| `/api/set?z4o=0` | désactive la zone Z5 |
| `/api/set?solo=4` | allume Z5 seule pendant 20 s |
| `/api/set?vitesse=75` | vitesse ×2 (50 = vitesse normale) |
