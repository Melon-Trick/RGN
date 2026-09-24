# Affectation fine et exécution de formations — 24 septembre 2026

ABI 1.88, Windows ARM64 Release. `navigateFormation` calcule les coûts de chaque
paire agent/place depuis une route fine puis une prévision du contrôleur réel,
affecte les places et publie chemins, objectifs et réservations atomiquement.
Les configurations et transports C++/C/Java partagent les contrats existants.
Les cinq dispositions générées ont chacune leur stratégie ; leurs 60 sorties
avant/après sont exactement identiques hors durée (`layout-equivalence.json`).

## Résultats

- Campagne complète : 209/209, dont 21 contrats de benchmark. Puis 11/12 ciblés
  après le contrôle strict des destinations : échec Dungeon conservé.
  Le point brut du corpus est 0,466667 m au-dessus du sol ; utiliser son endpoint
  projeté permet les quatre arrivées réelles avant/après édition, dans les deux
  sens (`ground-projected.log`). La régression de cible inaccessible reste stricte.
- Profil minimal final : 135/135. C/Java : 459 fonctions, 43 configurations,
  tests FFM/layouts, Gradle build/publication et mutations du garde passent.
- Groupes hétérogènes 4/16 agents : 40 arrivées avec objectifs explicites et
  40 via affectation fine, avec changement des objectifs en mouvement.
- Passage étroit : quatre arrivées, deux directions ; le grand corps reste
  du bon côté, le petit traverse. La distance seule affectait la mauvaise place.
- Volume : la sonde de clearance était plafonnée exactement au rayon des grands
  corps et rejetait même l'espace vide. Régression rouge avant correction,
  verte à trois échelles, deux sens, trois recherches, puis mur édité.
- 23 unités clang-tidy propres ; AST 1 420 fichiers, 8 167 méthodes, toujours
  157 fichiers non parsés entièrement. jscpd conserve les quatre clones d'imports
  Java (0,05 %, seuil zéro refusé). Aucun nouveau clone substantiel exact de production.
- Quatre comparaisons temporelles bornées passent : Engine, suivi, trajectoire,
  Volume, référence `441c3faa`. `diagnostic_passed` décrit cette campagne partielle ;
  le champ général `passed` n'est pas une validation du framework complet.

Les temps d'affectation fine à 16 agents sont **86–106 secondes** dans le dernier
rejeu fonctionnel concurrent. Ce coût N×M n'est pas interactif : profilage et
optimisation prioritaires. Les images affichent les mesures uniques réelles,
ni une moyenne isolée ni un benchmark accepté pour cette nouvelle opération.

## Limites restantes

Placement ≠ admission temporelle : un conflit ne cherche pas encore une autre
affectation. Une seule portion cinématique continue, sans action ni modèle
dynamique. Pas de forme rigide pendant le déplacement, de largeur extraite du
terrain, ni de consommateur Studio livré ici. LPA*/flow fields fins, CBS physique,
arbitrage de congestion et GPU restent ouverts. Aucun ticket clos.

Les traces compressées proviennent des exécutables natifs ; les images sont
reproductibles avec `tools/visualization/render_group_navigation.py --fine` et
`render_formation_navigation.py`. Images inspectées ; échelles spatiales cohérentes.
Provenance et hashes sources dans `provenance.json`. Les logs de compilation
intermédiaires refusés et la régression initiale sont conservés, sans les compter
comme des passages. WSL, macOS et inspections CLion non rejoués dans ce lot.
