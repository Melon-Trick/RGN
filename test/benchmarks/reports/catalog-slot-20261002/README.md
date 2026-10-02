# PLAN-001 — destination de formation conservée pendant le catalogue CBS

La copie d'un acteur destinée au catalogue perdait `formationSlot`. `planLeg`
ne réservait alors plus le déplacement de projection Ground dans la tolérance
autour de la place demandée. Six nouvelles scènes déclaraient une arrivée à
0,305–0,319 m de la place alors que la tolérance est de 0,25 m.

La copie conserve désormais cette identité et réutilise le contrôle existant.
Aucun algorithme, seuil, corps ou contrat public n'est remplacé. Le service natif
Engine possède ses propres requêtes ; ce correctif concerne la copie Studio et
n'établit pas la parité complète de l'exécution des formations sous ARCH-001.

## Validation Windows ARM64 Release

- Six scènes Ground CPU, LPA*, D* Lite et Bellman–Ford, aller/retour avec rotation,
  translation et inversion des acteurs : échec avant, succès après, 18 arrivées.
- Deux scènes Ground Vulkan : six arrivées ; catalogue, trafic et champs actifs.
- `coordination-variants` : 3/3 tests ; `compute-gpu` : 10/10 tests, avec corpus
  Recast avant/après édition ; `formation-routing` : 3/3 suites historiques.
- Clang-tidy : aucune alerte du code propriétaire ; racines VCS IDE conformes.
- `summary.json` mesure indépendamment la distance 3D aux places assignées.
  Les scènes, rapports natifs et audits balayés sont dans `evidence.zip` ; hashes
  dans `manifest.json`. Les réglages et quotas originaux sont conservés.

![Trajectoires et vitesses mesurées](ground-wall.png)

Le graphe trace les réservations et les mouvements observés ; le terrain n'y est
pas dessiné. Les scènes JSON contiennent le mur vertical et s'ouvrent dans Studio.

## Refus conservés

La campagne CPU complète avec mur passe 9/12 scènes. Les trois retours Volume
restent `noPath` dans le catalogue de quatre routes, sans épuiser le budget.
Le diagnostic LPA* reste refusé avec 200/400/800 pas d'attente, contre 100 dans
la scène originale. Cela ne démontre pas l'impossibilité géométrique du problème :
les conflits aux départs/buts et la diversité des candidats restent à qualifier.
Le filtre `--domain ground` borne le garde de cette correction ; `--obstacles`
sans filtre conserve l'intégralité de la campagne et renvoie un échec.

Les quatre lots PLAN-001 restent ouverts. Aucun refus n'est converti en succès.
