# STREAM-001 — Sélection des projections d'extrémités

Le défaut de destination à l'étage inférieur est corrigé sur le témoin Recast
`nav_test`, seed 42, paire 8. Le lot reste **partiel** : la campagne globale de
non-régression est en échec et les autres divergences du corpus restent ouvertes.

## Cause et contrat

Les halos de plusieurs tuiles contiennent la même position demandée. Le planner
choisissait une combinaison de providers selon le coût du trajet, même lorsqu'un
provider projetait la destination sur un autre étage. Le témoin historique
annonçait ainsi un succès à 4,987696 m de la demande.

Le streaming sélectionne maintenant les projections admissibles avant de chercher
le trajet. La politique `MultiDomainSettings::nearestEndpointProjection` est
optionnelle et désactivée par défaut pour les autres utilisateurs du planner.
Les projections et les segments utilisent le même ensemble de révisions lues.
Annulation, péremption et refus de budget restent propagés ; les destinations hors
couverture peuvent encore produire une frontière partielle lorsque celle-ci est demandée.

Chaque provider expose une incertitude spatiale dans `PathEstimate`. Pour Ground,
elle vaut `min(hypot(sqrt(2) * cellSize, cellHeight), agentHeight / 4)`.
Une projection est exclue si sa borne basse de distance dépasse la plus petite
borne haute des autres projections, à l'epsilon numérique de 0,0001 m près.
Cela conserve les écarts entre rasterisations indépendantes sans faire dépendre
le choix de la connectivité ou de l'ordre d'enregistrement. Les tolérances de
portails, marches et actions ne changent pas. L'estimation d'un point sur lui-même
utilise directement sa projection détaillée, sans recherche de corridor ni funnel.

Les structures publiques C++ changent de taille : recompiler les consommateurs C++.
Aucune structure ABI C/Java n'est modifiée dans ce lot. Le code natif reste générique.

## Régressions et corpus externe

- Le même test `ground_streaming_tests.cpp`, lié à la bibliothèque de référence
  `22556a5a`, échoue ; lié au candidat, il passe. Le terrain à deux étages est
  parcouru dans les deux sens, avec coordonnées négatives, deux résolutions coarse
  et une édition locale. Les trajets sur l'étage supérieur restent accessibles.
- Les tests du planner couvrent l'ordre des providers, la politique par défaut,
  les incertitudes des deux projections et les chemins partiels. Le provider Ground
  compare les estimations ponctuelles avec les projections des chemins matérialisés.
- Les 87 tests fonctionnels historiques passent sur chaque version en Release WSL ARM64.
- Le profil minimal passe intégralement : 66 tests par version, 17 contrats et
  17 benchmarks comparés sur huit séries avec contrôles de référence, Ground et
  avoidance désactivés (`core-regression.json.gz`). Ce succès ne couvre pas le
  plafond ni les changements de routes du streaming.
- Les six invocations du corpus Recast v1.6.0 totalisent 1 536 comparaisons :
  **zéro trajet perdu, mal formé, origine hors support ou erreur de requête**.
  Les succès supplémentaires passent de 36 à 6 ; les 49 différences de nombre
  d'actions subsistent. Les six extras restants sont dans `dungeon`, sans links
  (quatre avant édition, deux après). Les journaux et SHA-256 sont dans `audit.json`.
- Cinq unités modifiées passent clang-tidy avec la configuration du dépôt ; le
  formatage des neuf fichiers C++ modifiés passe. Ce contrôle ciblé ne clôt pas LINT-002.

Les approches rejetées sont conservées dans `rejected-approaches.json.gz` : propriété
du cœur de tuile, projection strictement la plus proche et tolérance d'un seul côté.
Elles perdaient des routes ou épuisaient le budget sur les scènes externes.

## Garde-fous encore en échec

La campagne complète s'arrête sur le contrat streaming : 332,087 ms dans la
première version, puis 474,454 ms dans la campagne avec projection ponctuelle
optimisée, pour un plafond inchangé de 320 ms. Cette seconde campagne chevauchait
le rejeu du corpus ; elle ne permet pas d'attribuer le dépassement au seul code.
Une exécution séquentielle ultérieure donne également une référence hors plafond
(355,156 ms ; candidat 362,204 ms). Ces mesures isolées ne constituent pas une
comparaison statistique ni une validation des performances.

Le diagnostic isolé suivant réutilise `regression.timing.measure_benchmark` avec
la politique existante : un échauffement, huit séries référence/candidat/contrôle,
aucune autre compilation ou campagne en parallèle. Les métriques fonctionnelles
du benchmark restent identiques et les contrôles de référence passent. Médianes
des 32 requêtes : **343,481 ms avant, 347,6495 ms après (+1,21 %)** ; maximum
candidat **412,374 ms**. La limite relative de 10 % est respectée, mais les huit
mesures candidat dépassent le plafond absolu de 320 ms : **diagnostic en échec**.
`query-controlled.json.gz` conserve commandes, échantillons et environnement.
La cause système de ces dépassements n'est pas établie ; aucun gain n'est revendiqué.

Le comparateur historique des 29 variantes est conservé sans modification et
refuse l'égalité stricte : 22 captures identiques, sept différentes. Les données
complètes compressées et `route-differences.json` permettent leur revue :

| Cas | Différence observée |
| --- | --- |
| 12, 14 | Demande `(30,30,0)` → `(66,66,0)` : départ `(31,31,0.2)` → `(31,30,0.2)` et arrivée `(65,65,0.2)` → `(66,65,0.2)`, plus proches des demandes ; 102 → 103 points |
| 15 | Même demande avec budget limité et résultat partiel : départ plus proche, frontière finale inchangée ; 127 → 128 points |
| 20, 21, 24, 25 | Destination hors couverture : `noPath` dès la projection, au lieu de `budgetExceeded` pendant une recherche sans destination admissible |

Ces changements de comportement sont expliqués, mais la campagne globale ne
devient pas verte pour autant. Aucun seuil, workload ni comparateur historique
n'est assoupli. Il reste à terminer la validation des performances, décider du
contrat de référence de ces variantes et examiner les six extras et 49 différences
d'actions. Le `.btscase` historique absent et la certification physique restent hors preuve.

## Reproduire les images

Depuis la racine, avec les deux bibliothèques Release déjà construites :

```sh
build/visual-venv/bin/python test/fixtures/recast-v1.6.0/endpoint-projection-20260911/replay.py \
  --reference-source build/native-regression-reference \
  --reference-build build/native-regression-reference-build \
  --candidate-build build/Linux/native-performance \
  --output build/stream-001-endpoint/new-evidence
```

Utiliser un répertoire de sortie neuf. Le script compile le même test contre les
deux bibliothèques, vérifie l'échec avant et le succès après, puis appelle le renderer
partagé. Les JSON natifs, commandes et empreintes sont conservés. Les temps inscrits
sur les images sont ceux des captures individuelles, pas des benchmarks statistiques.

![Avant : faux succès sur l'étage inférieur](before.png)

![Après : aucune liaison entre les étages](after.png)
