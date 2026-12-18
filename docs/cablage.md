# Câblage de l'enseigne sur la carte (v4.3 / v5)

On regarde la carte côté composants, avec le bornier secteur en haut à gauche.
- Les fils **IN** (+, côté anode, patte longue) de chaque élément vont sur une borne **COM**. Elles sont toutes reliées entre elles.
- Les fils **OUT** (−, côté cathode) vont chacun sur **leur** borne Z.

Le canal Z8 de la carte est en panne : il n'est pas utilisé.

| Borne | Élément | LEDs | Bornier |
|---|---|---|---|
| Z1 | Kebab 1 (partie extérieure) | 15 orange | J101 haut, gauche |
| Z2 | Kebab 2 (partie centrale) | 18 orange | J101 haut, droite |
| Z3 | Kebab 3 (partie centrale) | 18 orange | J103 haut, gauche |
| Z4 | Kebab 4 (partie extérieure) | 15 orange | J103 haut, droite |
| Z5 | Contour bleu, circuit 2 | ≈ 15 bleues | J105 haut, gauche |
| Z6 | Contour bleu, circuit 1 | ≈ 15 bleues | J105 haut, droite |
| Z7 | Contour bleu, circuit 3 | ≈ 16 bleues | J107 haut, gauche |
| Z8 | **non utilisée** | — | J108 bas, gauche |
| Z9 | Texte KEBAB | ≈ 70 rouges | J108 bas, droite |
| Z10 | Texte DONER | ≈ 70 orange | J110 bas, gauche |
| Z11 | Cadre bleu (moitiés gauche + droite **en série**) | 64 bleues | J110 bas, droite |
| Z12 | Plaques chauffantes (moitiés gauche + droite **en série**) | 54 rouges | J112 bas, gauche |
| Z13 | Contour de la broche | 50 orange | J112 bas, droite |
| Z14 | Déco rouge + déco verte (**en série**) | 8 rouges + ≈ 18 vertes | J114 bas, gauche |

**Mise en série** : relie le OUT d'un élément au IN du suivant. Le premier IN va sur COM, le dernier OUT sur la borne Z. Toutes les liaisons sont au potentiel du secteur : soude-les et isole-les avec de la gaine thermorétractable.

**Secteur** : phase (marron) sur L, neutre (bleu) sur N. La terre éventuelle se relie au cadre métallique de l'enseigne, pas à la carte.

Luminosités simulées (SPICE) avec ce câblage : toutes les zones gardent au moins 92 % de leur luminosité de conception (`simulation/electrique/plan13_simple.json`).
