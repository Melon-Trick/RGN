# Clearance : kernel de rangées partagé

Campagne du 12–13 octobre 2026, référence `fda55983`, GCC13 Release Linux
x86_64 et Windows. ABI1.125, quotas et schéma inchangés. Ce lot optimise la
préparation des routes ; il ne réduit pas le travail abstrait du solveur CBS.

## Changement et contrats

La projection de rangée réutilise `gridVoxelBounds` et ses clamps y/z ; x reste
celui du point. Le produit scalaire est le kernel public existant de norme au
carré. Les deux appels externes par rangée disparaissent, sans nouvelle formule
de grille ni réassociation de la norme binary32.

`RoundedDistanceThreshold` garde localement le seuil float et son carré exact
binary64. Il certifie seulement `sqrt(normSquared) >= seuil` ; autrement, la
racine arrondie initiale décide, y compris aux égalités et sous-débordements.
Le carré est calculé une fois, puis renouvelé si une feuille réduit le résultat.
Les préconditions numériques restent celles du field et du kernel ; les flags
d'exception flottante ne font pas partie du résultat de ce calcul privé.

Revue ARCH-001 : deux contrats de valeurs/calcul dans leurs propriétaires
géométriques, kernel unique sous `ReadonlyVoxelOccupancy`, snapshot emprunté et
stable, ordre de visite conservé, aucune allocation ou rétention nouvelle.
Le seuil occupe 16 octets locaux sur ces builds. Aucun mode, réglage métier,
transport ou algorithme Java ajouté. La conformité architecturale globale reste
ouverte ; les performances des autres plateformes ne sont pas qualifiées.

## Appels effectivement comptés

Sondes séparées des timings, wrappers GNU des vraies fonctions natives.
Chaque différence de projections et de distances est exactement le nombre de
rangées. Toutes les décisions et consultations de feuilles sont identiques.

| Aperçu, zéro pas | Rangées | Racines avant → après | Projections de boîte avant → après | Distances avant → après |
| --- | ---: | ---: | ---: | ---: |
| 24, aller mixte exact | 235 401 150 | 235 401 150 → 47 733 036 | 240 214 548 → 4 813 398 | 262 758 281 → 27 357 131 |
| 24, retour ordre borné1,25 | 218 566 289 | 218 566 289 → 44 811 435 | 223 029 286 → 4 462 997 | 244 253 249 → 25 686 960 |
| 12, aller borné1,25 | 60 303 636 | 60 303 636 → 12 476 826 | 61 535 164 → 1 231 528 | 69 260 683 → 8 957 047 |

Les carrés de seuil sont évalués 4 810 734 / 4 460 889 / 1 230 812 fois,
exactement une fois par requête dans ces aperçus. Ils ne visitent aucune feuille
occupée après la borne propagée ; les tests d'oracle couvrent séparément les
feuilles et les réductions successives. Tous les champs des rapports, sauf les
durées suffixées `_ms`, `_us`, `_ns`, sont identiques, ressources comprises.

## Cinq catégories retenues

1. GCC13/Clang22 UBSan, quatre arrondis : chacun 1 593 743 décisions de racines,
   193 965 projections/normes bit à bit et 38 400 requêtes contre l'oracle de
   boîtes. Variations d'échelles, translations, densités, limites ULP et extrêmes.
   Le défaut injecté qui oublie de renouveler le seuil échoue sur la dernière
   rangée visitée alors que l'oracle de valeurs seul passe ; main passe.
2. Volume10/10 : masques statiques/dynamiques, snapshots/suppressions,
   propagation, grands corps, capture fine, éditions, requêtes et mouvement.
3. CBS/Recast24/24 : contrats, optimalité, domaines, corpus Dungeon/Undulating
   édités et deux directions. Les limitations des huit grands exacts restent.
4. Mouvement/Studio12/12, puis toute la suite Java FFM, contrats et Javadoc.
   Aucun transport ou identité publique modifié ; audit numérique164 inchangé,
   IDE limité au dépôt principal et diff propre.
5. Trois catalogues instrumentés ci-dessus et comparatif natif sans sonde :
   profil `native-common`, échauffement1, huit triplets, CPU0 pour chaque enfant,
   seuils10%/5ms inchangés. Médianes **25 285,754 → 20 479,275 ms, −19,0%** ;
   contrôle24 803,065 ms stable dans les deux directions. Verdict `passed`.
   Durée mesurée `build_ms`, même scène mixte exacte,1M/4096/64Mio, zéro pas.

Captures réelles `cpu-clock:u`,199Hz, DWARF32K : parents inconnus0%/0,0235%,
aucune feuille inconnue. Clearance inclusive28,73%→14,31% ; échantillonnage de
trajectoire12,25%→15,04%, prochaine cible. Les parts peuvent se recouvrir et
leur redistribution ne démontre pas une régression d'une autre famille.

Deux essais antérieurs (carré répété, puis carré local seul) ont des contrôles
de temps inconclusifs ; leurs sources, rapports, captures disponibles et refus
restent archivés. Aucun de leurs temps n'est utilisé comme un passage.

![Racines réellement évaluées](clearance-roots.png)

![Huit triplets contrôlés](clearance-timing.png)

## Périmètre et preuves

Ces aperçus n'ajoutent aucune arrivée physique. Les quotas exacts originaux et
leurs refus sont conservés. Le gain concerne ce corpus/configuration ; il ne
qualifie ni toutes les boucles, ni les cas exacts encore ouverts, ni le projet
entier. `summary.json`, `manifest.json`, `evidence.zip` et les quatre archives
`perf-*.zip` retiennent sources, entrées, replays, scripts, durées, captures et
SHA-256. Les ZIP sont relus et vérifiés entrée par entrée.
