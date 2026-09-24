# Coût géométrique des segments any-angle — 24 septembre 2026

Le profilage de la formation révèle des recherches diagonales à 370 ms dans un
volume vide, contre environ 2 ms pour leur prévision physique. Le coût d'un segment
sans pondération additionnait les déplacements entre centres de voxels traversés
par DDA : 0,816098 m de longueur était facturé 1,25. Cet escalier artificiel
pénalisait Theta*/Lazy Theta* et contredisait leur estimation euclidienne.

Le coût vaut maintenant la longueur réelle lorsqu'aucune politique de coût/filtre
ou pondération ne s'applique. Les modes pondérés gardent leurs règles. Raycast,
validation continue du corps, rayon, clearance et génération restent inchangés.
Pas de nouveau cache ni de suppression de contrôles ; les prototypes de cache et
pruning mesurés pendant le diagnostic n'ont pas été retenus.

## Preuves

- Test rouge conservé, puis coût géométrique vérifié à trois échelles, deux
  directions, avec invariance par subdivision. Les prix par voxel restent actifs.
  Theta*/Lazy Theta* passent les diagonales en 28–42 expansions, quota fixé à 128.
- 209/210 tests complets : seul le contrat comparant réparation locale et recherche
  complète refuse. Après sa revue décrite ci-dessous : 3/3 tests concernés passent.
  Aucun autre échec de la campagne, corpus Recast et mondes édités inclus.
- Profil minimal : 136/136. Java FFM et layouts passent. Trois unités clang-tidy
  propres après correction des includes. Audit AST : 1 421 fichiers, 8 170 méthodes,
  157 fichiers avec erreurs de parsing historiques ; quatre clones d'imports Java,
  seuil jscpd zéro toujours refusé. Aucune prétention de zéro duplication globale.
- Les 25 056 états de groupes et 738 lignes du passage étroit sont exactement
  identiques au lot précédent (`trace-equivalence.json`). Les anciens CSV compressés
  restent dans `../formation-routing-20260924`, sans duplication ici.
- Sur le rejeu fonctionnel, affectation fine de 16 agents : 1 699,83 / 1 705,05 ms
  dans les deux sens, contre 106 008 / 86 020,2 ms. Groupes complets : 7,04 s contre
  347,19 s. Mesures uniques en campagne fonctionnelle, pas une médiane isolée.
- 20 comparaisons historiques passent sans changement de métrique ni de seuil.
  Le rapport global conservé reste refusé sur `navigation-pipeline`, avant la
  correction du contrat. Aucun refus n'a été écrasé par une relance.

## Revue du benchmark navigation-pipeline

La réparation conserve son suffixe et recherche une cible de raccordement différente
du but final. Imposer qu'elle explore toujours moins de nœuds que la recherche
complète est faux lorsque le but final devient beaucoup plus facile à atteindre.
Les deux s'améliorent : réparation 165 → 123 ; recherche complète 513 → 16.
L'ancien scénario est conservé. La comparaison croisée est remplacée par deux
plafonds indépendants **165 / 513**, exactement les valeurs historiques retenues.
Le contrat de réparation longue, ses plafonds et les contrôles de collision,
clearance, réutilisation et raccourcissement du trajet restent présents.

La nouvelle métrique change aussi six sorties du pipeline : 21 → 28 points,
74,08 → 74,31 m (contre 88 m bruts), 80 → 79 échantillons de corridor,
2 → 3 segments lissés, puis les deux nombres d'expansions ci-dessus. Le trajet
reste validé par l'oracle corporel. Ces changements sont explicitement examinés,
pas assimilés à une égalité fonctionnelle avec l'ancienne référence.
`review-timing.py` verrouille ces six couples de valeurs ; toutes les autres
métriques gardent les règles du framework. Sur huit paires et leurs contrôles,
la médiane passe de **474,03 à 439,36 ms**, contrôle référence stable.
Le profil global n'a reçu aucune exemption permanente ; une future campagne doit
prendre une référence postérieure à cette correction sémantique.

## Suite

1,7 s reste trop élevé pour une interaction immédiate : réduire/paralléliser la
matrice fine, puis raccorder Studio et les autres consommateurs PLAN-001.
Arbitrage de congestion, actions/modèles réservés, graphes fins incrémentaux/flow
fields, CBS physique et GPU restent ouverts. Aucun ticket clos, aucune validation
WSL/macOS/CLion revendiquée. L'image est générée depuis les sorties natives par
`render_group_navigation.py --fine` et a été inspectée.
