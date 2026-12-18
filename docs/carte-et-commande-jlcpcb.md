# Carte « Affiche LED ESP32 » v3 : 14 zones indépendantes

Cette version remplace **toute l'électronique d'origine** : la carte A (broche kebab), la carte B (contour), le bloc condensateurs C, les diodes et les résistances. On ne garde que **les LEDs et leurs fils**.

Sur la carte, assemblée par JLCPCB, on branche :
- le **230 V** sur le bornier « L 230V~ N » (en haut à gauche) ;
- les **zones animées Z1 à Z7** sur la rangée de borniers du **haut** ;
- les **zones fixes Z8 à Z14** sur la rangée de borniers du **bas**.

Chaque zone s'allume, s'éteint et varie de 0 à 100 % indépendamment des autres.

---

## 1. Les 14 zones

| Bornier | Zone | Origine | LEDs | Tension estimée | GPIO |
|---|---|---|---|---|---|
| Z1 | Kebab 1 | carte A | 15 orange | 30 V | 16 |
| Z2 | Kebab 2 | carte A | 18 orange | 36 V | 17 |
| Z3 | Kebab 3 | carte A | 18 orange | 36 V | 18 |
| Z4 | Kebab 4 | carte A | 15 orange | 30 V | 19 |
| Z5 | Contour 1 | carte B | 15 bleues | 43 V | 21 |
| Z6 | Contour 2 | carte B | 15 bleues | 43 V | 22 |
| Z7 | Contour 3 | carte B | 16 bleues | 46 V | 23 |
| Z8 | Texte DONER | bloc C | 70 orange | 140 V | 25 |
| Z9 | Texte KEBAB | bloc C | 70 rouges | 140 V | 26 |
| Z10 | Contour de la broche | bloc C | 50 orange | 100 V | 27 |
| Z11 | Cadre bleu | bloc C | 64 bleues | 185 V | 32 |
| Z12 | Plaques chauffantes | bloc C | 54 rouges | 108 V | 33 |
| Z13 | Déco rouge | bloc C | 8 rouges | 16 V | 4 |
| Z14 | Déco verte | bloc C | 15 à 20 vertes | ≈ 52 V | 14 |

Pour les 4 parties du kebab, j'ai réparti les 66 LEDs en 15 + 18 + 18 + 15. Les tensions sont estimées à ≈ 2 V par LED orange ou rouge et ≈ 2,9 V par LED bleue ou verte.

**Chaque canal a deux résistances « ballast » 2512 1 W en série (R6xx + R7xx).** Leur valeur est calculée pour la tension de chaque zone : voir la page 4 du PDF de schéma. Ces résistances prennent une partie de la chaleur à la place du MOSFET et font que la chaîne s'allume bien, même si le secteur est un peu bas (207 V).

**14 zones, c'est le maximum avec une ESP32 DevKit.** Il ne reste aucune GPIO sûre de libre : 0, 2, 12 et 15 perturbent le démarrage, et 34 à 39 sont des entrées seules.

**WLED gère au maximum 10 sorties sur une ESP32 classique.** Avec WLED, seules Z1 à Z10 seraient pilotables. Utilise plutôt le programme fourni (`AfficheLED.ino`), qui gère les 14 zones.

---

## 2. Séparer le bloc C en 7 zones (avant de commander)

Les calculs supposent que **chaque élément (DONER, KEBAB, cadre bleu…) est UNE seule chaîne** : un fil d'entrée (+) et un fil de sortie (−). C'est probable, mais il faut le vérifier, car ça change les valeurs de la BOM.

1. Débranche l'enseigne et attends 5 minutes. Vérifie au multimètre qu'il reste moins de 5 V sur le gros condensateur « 205J ».
2. Au dos de l'enseigne, suis le fil qui quitte chaque élément pour rejoindre le bloc C. Pour chaque élément, compte **combien de fils arrivent et combien repartent**.
3. Les fils communs (+) viennent tous du « + » du pont de diodes : ils iront sur les bornes **COM**. Les fils de retour (−) vont vers le bloc C. Dessoude ou coupe chaque retour au ras du bloc, puis colle une étiquette Z8, Z9…
4. Vérifie chaque zone **avant** de jeter l'ancienne électronique. Mets les 2 pointes du multimètre en mode « diode » sur le + et le − d'une LED de l'élément : elle s'allume faiblement.

**Trois cas possibles :**

| Ce que tu trouves | Ce que ça veut dire | Que faire |
|---|---|---|
| 1 fil d'entrée + 1 fil de retour | une seule chaîne | rien, la carte est prévue pour ça |
| 2 fils de retour pour le même élément | 2 chaînes en parallèle (2 × 35 LEDs, par exemple) | les 2 retours sur la même borne Z. **Préviens-moi avant de commander** : il faut doubler le courant (Rs 33 Ω) et revoir le ballast de ce canal. |
| le retour d'un élément part vers le début d'un autre élément | 2 éléments en série dans une même chaîne | ils ne peuvent pas être séparés sans recâbler. Mets-les sur une seule borne Z : un canal restera libre. |

Si une chaîne dépasse environ **95 LEDs bleues ou 130 LEDs rouges**, elle s'allumera mal en 230 V. Elle était forcément coupée en deux à l'origine : cherche le deuxième fil.

---

## 3. Commander chez JLCPCB

Fichiers à déposer :
- `GERBER_affiche_led_esp32_v3.zip` ;
- `BOM_affiche_led_esp32_v3.csv` ;
- `CPL_affiche_led_esp32_v3.csv`.

1. Page d'accueil JLCPCB : dépose le **Gerber** (2 couches, **138 × 186,5 mm**, 1,6 mm, HASL sans plomb).
2. Active **PCB Assembly** :
   - **Economic** ;
   - **Top Side** ;
   - quantité 2 ;
   - **Confirm Parts Placement : Yes**.
3. Clique sur **NEXT**, puis **NEXT** encore. Dépose la **BOM** et le **CPL**, puis clique sur **Process BOM & CPL**.
   - **Ne passe pas** par le « Service de sélection de composants » à 10 $ : tous les composants ont déjà leur référence LCSC.
4. Vérifie que les **23 lignes** sont cochées (**175 composants**). Dans l'aperçu du placement, contrôle :
   - le point de la broche 1 des 14 TLP250H, **tourné vers l'ESP32** (rangée du haut : point en bas ; rangée du bas : point en haut) ;
   - la bande des diodes, du côté de la pastille carrée ;
   - le « + » des condensateurs.
   Si un composant est tourné de 90° ou 180°, corrige-le dans l'aperçu.
5. Valide le devis.

À souder toi-même : **2 barrettes femelles 1×19** pour l'ESP32.
- **J4** (rangée du haut de l'îlot) est commune aux deux modèles.
- Ajoute **J3** pour une DevKitC officielle (rangées à 25,4 mm), ou **J5** pour un clone étroit (22,86 mm).

Le bouton est optionnel : poussoir sur le bornier **BOUTON**.

---

## 4. Câblage

- **L / N** : cordon secteur. La phase L passe par le fusible.
- **COM** (7 bornes reliées entre elles, 4 en haut et 3 en bas) : tous les fils **communs** (+). Tu peux mettre plusieurs fils par borne.
- **Z1 à Z14** : le fil de **retour** (−) de chaque zone, suivant le tableau du § 1. La sérigraphie indique « Zx COM Zy » au-dessus de chaque bornier.
- **À retirer** de l'enseigne : les cartes A et B, le bloc condensateurs C (205J, 474J, 334J), les diodes et les résistances. Isole chaque fil inutilisé avec de la gaine thermorétractable.

---

## 5. Chaleur

Le régulateur de courant est linéaire. L'énergie qui n'est pas utilisée par les LEDs part en chaleur dans les MOSFET et les résistances ballast.

- **14 zones à 100 % : environ 16,5 W de chaleur sur la carte**, pour environ 5,6 W de lumière utile. Les zones courtes chauffent le plus : déco rouge, kebab et contour.
- Le boîtier v3 a des fentes au-dessus des deux rangées de MOSFET et sur les côtés. Monte-le **fentes du couvercle vers le haut, ou à la verticale**, jamais enfermé sans circulation d'air.
- À 50 % de luminosité générale, la chaleur est divisée par deux environ. En usage normal, l'animation d'origine allume rarement tout en même temps.
- Pour moins de chaleur et un peu moins de lumière, remplace dans la BOM la ligne **R5xx 68 Ω** par **91 Ω** (≈ 7 mA, LCSC C4407) : il y aura environ 25 % de chaleur en moins.

---

## 6. Programme

`AfficheLED/AfficheLED.ino` gère les 14 zones avec les noms du tableau. Tu peux les renommer dans la page web.

Le premier effet, **« Animation d'origine »**, reproduit l'enseigne :
- Z1 à Z4 (kebab) à tour de rôle ;
- Z5 à Z7 (contour) en chenillard rapide sur 3 phases ;
- Z8 à Z14 allumées en fixe.

Les autres effets sont Fixe, Respiration, Chenillard, Vague, Scintillement, Clignotement, Alternance et Remplissage. Tu peux aussi régler la vitesse, la luminosité générale, la luminosité de chaque zone et une programmation horaire.

À la mise sous tension, la zone Z14 (GPIO14) peut clignoter un instant pendant le démarrage de l'ESP32. C'est sans conséquence.

Le code a été vérifié (syntaxe C++ et JavaScript) mais **pas compilé pour l'ESP32 ici**. Si l'IDE Arduino signale une erreur, envoie-la-moi.

---

## 7. Sécurité et vérifications faites

- **DRC KiCad : 0 erreur électrique, 0 connexion manquante.**
  - Les seuls chevauchements restants sont les marges de dessin entre TLP250H voisins (≈ 0,3 mm). Les corps des composants ne se touchent pas.
  - Les autres avertissements concernent la sérigraphie.
- **Isolation** : 6 mm entre l'îlot basse tension (ESP32) et le secteur. Trois fentes fraisées : une sous chaque rangée de photocoupleurs et une sous le module HLK-5M05. Au moins 1,5 mm entre conducteurs secteur. Le fichier `.kicad_dru` impose ces règles.
- **Premier essai** : avec une lampe à incandescence en série et un différentiel 30 mA. Fais tourner **30 minutes à 100 %**, puis, après avoir débranché, vérifie la température des MOSFET et des résistances 2512.
- **Boîtier** : `boitier/boitier_v3_base.stl` et `boitier_v3_couvercle.stl` en **PETG ou ASA** (pas de PLA). Le boîtier mesure 185 × 203,5 mm avec les pattes et tient sur un plateau de 220 mm. Il a 3 presse-étoupes M16 : secteur et Z1-Z7 à l'arrière, Z8-Z14 à l'avant.
